#ifndef PARKING_DOMAIN_PARKINGLOT_H
#define PARKING_DOMAIN_PARKINGLOT_H

#include "domain/common/Types.h"
#include "domain/entity/CashLedger.h"
#include "domain/entity/MonthlyPassRegistry.h"
#include "domain/entity/SessionRegistry.h"
#include "domain/entity/TicketCardPool.h"
#include "domain/entity/Zone.h"
#include "domain/port/IClock.h"
#include "domain/port/INotifier.h"
#include "domain/port/IReportExporter.h"
#include "domain/port/IStorage.h"
#include "domain/service/ShiftReportGenerator.h"
#include "domain/service/ZoneOccupancyMonitor.h"
#include "domain/value/CashEntry.h"
#include "domain/value/DateTime.h"
#include "domain/value/FeeSchedule.h"
#include "domain/value/LotSnapshotData.h"
#include "domain/value/Money.h"
#include "domain/value/ShiftReportData.h"

#include <array>
#include <optional>
#include <string>

namespace parking {

// CAM KẾT: ParkingLot chỉ ĐIỀU PHỐI (ủy thác cho entity/sổ/policy), không phải God Object.
// Phụ thuộc ngoài được tiêm qua constructor (tham chiếu, không sở hữu, không null).
// THỨ TỰ KHAI BÁO THÀNH VIÊN QUAN TRỌNG: bên quan sát phải khai báo SAU đối tượng bị quan sát
// (C++ hủy ngược thứ tự) -> sessions_ & ledger_ khai báo TRƯỚC reports_.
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
    // Chiếm/trả một chỗ rồi báo monitor (dùng cho luồng vào/ra do Quý ghép). Ném thì không đổi gì.
    void occupyZone(ZoneKind kind);
    void releaseZone(ZoneKind kind);
    // Báo monitor kiểm tra mức lấp đầy của khu (lỗi INotifier bị cô lập bên trong monitor).
    void observeZone(ZoneKind kind);
    const ZoneOccupancyMonitor& occupancyMonitor() const { return monitor_; }
    const TicketCardPool& ticketCards() const { return cards_; }

private:
    IClock& clock_;
    IStorage& storage_;
    INotifier& notifier_;

    Zone& mutableZone(ZoneKind kind) { return zones_[static_cast<std::size_t>(kind)]; }
    std::optional<CashEntry> makePassCashEntry(CashCategory category, const Money& amount, const DateTime& at) const;

    // Sở hữu giá trị theo thứ tự an toàn vòng đời (MC2). C++ hủy ngược thứ tự khai báo nên:
    // - passes_ khai báo TRƯỚC sessions_ (chính sách tính tiền thẻ tháng của lượt gửi quan sát MonthlyPass, bị hủy trước);
    // - zones_ khai báo TRƯỚC monitor_ (monitor quan sát Zone); sessions_ & ledger_ TRƯỚC reports_.
    MonthlyPassRegistry passes_;
    std::array<Zone, kZoneCount> zones_;
    TicketCardPool cards_;
    SessionRegistry sessions_;
    CashLedger ledger_;
    ShiftReportGenerator reports_;
    ZoneOccupancyMonitor monitor_;
    FeeSchedule fee_;  // biểu phí hiện hành (Huy sẽ thêm updateFeeSchedule); thẻ tháng đọc giá từ đây
    bool overflowMotorbikeToCar_ = false;
    bool lastSnapshotSaveFailed_ = false;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_PARKINGLOT_H
