#ifndef PARKING_DOMAIN_PARKINGLOT_H
#define PARKING_DOMAIN_PARKINGLOT_H

#include "domain/common/Types.h"
#include "domain/entity/CashLedger.h"
#include "domain/entity/HoldRegistry.h"
#include "domain/entity/MonthlyPassRegistry.h"
#include "domain/entity/SessionRegistry.h"
#include "domain/entity/TicketCardPool.h"
#include "domain/entity/Zone.h"
#include "domain/port/IClock.h"
#include "domain/port/INotifier.h"
#include "domain/port/IReportExporter.h"
#include "domain/port/IStorage.h"
#include "domain/pricing/IPricingPolicy.h"
#include "domain/service/OvernightScanner.h"
#include "domain/service/ShiftReportGenerator.h"
#include "domain/service/ZoneOccupancyMonitor.h"
#include "domain/value/CashEntry.h"
#include "domain/value/DateTime.h"
#include "domain/value/ExitQuote.h"
#include "domain/value/FeeSchedule.h"
#include "domain/value/LotSnapshotData.h"
#include "domain/value/Money.h"
#include "domain/value/ShiftReportData.h"

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace parking {

// CAM KẾT: ParkingLot chỉ ĐIỀU PHỐI (ủy thác cho entity/sổ/policy), không phải God Object.
// Phụ thuộc ngoài được tiêm qua constructor (tham chiếu, không sở hữu, không null).
// THỨ TỰ KHAI BÁO THÀNH VIÊN QUAN TRỌNG: bên quan sát phải khai báo SAU đối tượng bị quan sát
// (C++ hủy ngược thứ tự) -> passes_ trước sessions_; sessions_ & ledger_ trước scanner_/reports_.
// Mỗi thành viên thêm phương thức của mình vào đây theo bảng phân công trong README.
class ParkingLot {
public:
    ParkingLot(IClock& clock, IStorage& storage, INotifier& notifier);

    ParkingLot(const ParkingLot&) = delete;
    ParkingLot& operator=(const ParkingLot&) = delete;

    DateTime now() const { return clock_.now(); }

    // --- Phần Trần Nguyên Phong (YC3 & MC2 lưu trữ) ---
    bool persist();
    bool lastSnapshotSaveFailed() const { return lastSnapshotSaveFailed_; }

    void recordGateCash(CashCategory category,
                        const Money& amount,
                        std::optional<SessionId> sessionId = std::nullopt);
    void recordPassCash(CashCategory category, const Money& amount);

    ShiftReportData previewShiftReport() const;
    ShiftReportData exportShiftReport(ReportMode mode, IReportExporter& exporter);

    LotSnapshotData snapshot() const;
    bool loadFromStorage();

    const CashLedger& cashLedger() const { return ledger_; }
    const DateTime& currentShiftStart() const { return reports_.currentShiftStart(); }

    // --- Phần Nguyễn Văn Thiện Quý: luồng cổng (MC1) & tạm giữ (YC2) ---
    // passCode rỗng = gửi bằng thẻ lượt (cấp mã từ kho); ngược lại gửi bằng thẻ tháng.
    const ParkingSession& enterVehicle(VehicleType type, const std::string& plate, const std::string& passCode = "");
    // Ra hai bước: báo giá (không đổi trạng thái) -> confirmExit tính lại tại now và so với báo giá cũ.
    ExitQuote quoteNormalExit(CardKind cardKind, const std::string& cardCode, const std::string& plate) const;
    // cardCode rỗng: tìm lượt theo biển số (khách mất thẻ không đọc được mã).
    ExitQuote quoteExceptionExit(ExitReason reason, CardKind cardKind, const std::string& cardCode,
                                 const std::string& plate) const;
    void confirmExit(const ExitQuote& quote);
    void placeHold(SessionId sessionId, const std::string& reason, const std::string& createdBy);
    void liftHold(SessionId sessionId, const std::string& liftedBy, const std::string& note);
    std::vector<const SecurityHold*> activeHolds() const { return holds_.activeHolds(); }

    // --- Phần Trần Gia Huy: rà soát qua đêm (YC1), biểu phí, cách tính tiền (MC3) ---
    std::vector<OvernightItem> scanOvernight() const { return scanner_.scan(clock_.now()); }
    void updateFeeSchedule(const FeeScheduleSpec& spec);  // số phiên bản tự tăng
    const FeeSchedule& currentFeeSchedule() const { return fee_; }
    // Tiền phải trả nếu lượt ra bình thường ngay lúc này.
    Money currentFee(SessionId sessionId) const;
    std::vector<const ParkingSession*> openSessions() const { return sessions_.openSessions(); }
    const SessionRegistry& sessions() const { return sessions_; }

    // --- Phần Trần Hoàng Pho: thẻ tháng (MC2) ---
    // Mỗi thao tác: kiểm tra đủ -> ghi events.log -> mới đổi bộ nhớ -> lưu bản chụp. Lỗi ghi tệp thì bộ nhớ không đổi.
    const MonthlyPass& registerMonthlyPass(const std::string& plate);
    const MonthlyPass& renewMonthlyPass(const std::string& code);
    const MonthlyPass& reportLostMonthlyPass(const std::string& code);
    const MonthlyPass* findPass(const std::string& code) const { return passes_.find(code); }
    const MonthlyPassRegistry& passes() const { return passes_; }

    // --- Phần Trần Hoàng Pho: phân khu & điều tiết (YC4) ---
    const Zone& zone(ZoneKind kind) const { return zones_[static_cast<std::size_t>(kind)]; }
    bool overflowEnabled() const { return overflowMotorbikeToCar_; }
    void setOverflowMotorbikeToCar(bool enabled);
    void changeZoneCapacity(ZoneKind kind, int newCapacity);
    void changeZoneThreshold(ZoneKind kind, int newThreshold);
    // Phân khu sẽ đỗ cho loại xe này: khu của loại xe; xe máy khu đầy + bật điều tiết + khu ô tô còn chỗ -> khu ô tô.
    // Ném DomainError nếu không còn chỗ. Không đổi trạng thái.
    ZoneKind chooseZone(VehicleType type) const;
    // Báo monitor kiểm tra mức lấp đầy của khu (lỗi INotifier bị cô lập bên trong monitor).
    void observeZone(ZoneKind kind);
    const ZoneOccupancyMonitor& occupancyMonitor() const { return monitor_; }
    const TicketCardPool& ticketCards() const { return cards_; }

private:
    // Điểm DUY NHẤT chọn cách tính tiền (lúc nhận xe và lúc nạp lại theo key).
    static std::unique_ptr<const IPricingPolicy> makePricingPolicy(const std::string& key, const MonthlyPass* pass);
    const ParkingSession& requireOpenSession(CardKind kind, const std::string& cardCode) const;
    void requireNotHeld(SessionId sessionId) const;

    IClock& clock_;
    IStorage& storage_;
    INotifier& notifier_;

    Zone& mutableZone(ZoneKind kind) { return zones_[static_cast<std::size_t>(kind)]; }
    std::optional<CashEntry> makePassCashEntry(CashCategory category, const Money& amount, const DateTime& at) const;
    void recordCashInternal(CashCategory category,
                            const Money& amount,
                            bool collectedAtGate,
                            std::optional<SessionId> sessionId);

    // Sở hữu giá trị theo thứ tự an toàn vòng đời (MC2, D3 §4.2). C++ hủy ngược thứ tự khai báo nên:
    // sessions_ (cách tính tiền quan sát thẻ tháng) bị hủy trước passes_;
    // monitor_, scanner_, reports_ bị hủy trước những gì chúng đọc.
    FeeSchedule fee_;  // biểu phí hiện hành
    MonthlyPassRegistry passes_;
    TicketCardPool cards_;
    std::array<Zone, kZoneCount> zones_;
    SessionRegistry sessions_;
    HoldRegistry holds_;
    CashLedger ledger_;
    ZoneOccupancyMonitor monitor_;
    OvernightScanner scanner_;
    ShiftReportGenerator reports_;
    bool overflowMotorbikeToCar_ = false;
    bool lastSnapshotSaveFailed_ = false;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_PARKINGLOT_H
