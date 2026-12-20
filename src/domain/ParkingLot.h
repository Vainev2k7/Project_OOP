#ifndef PARKING_DOMAIN_PARKINGLOT_H
#define PARKING_DOMAIN_PARKINGLOT_H

#include "domain/common/Types.h"
#include "domain/entity/CashLedger.h"
#include "domain/entity/SessionRegistry.h"
#include "domain/port/IClock.h"
#include "domain/port/INotifier.h"
#include "domain/port/IReportExporter.h"
#include "domain/port/IStorage.h"
#include "domain/service/ShiftReportGenerator.h"
#include "domain/value/CashEntry.h"
#include "domain/value/DateTime.h"
#include "domain/value/LotSnapshotData.h"
#include "domain/value/Money.h"
#include "domain/value/ShiftReportData.h"

#include <optional>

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

private:
    IClock& clock_;
    IStorage& storage_;
    INotifier& notifier_;

    // Sở hữu giá trị theo thứ tự an toàn vòng đời (MC2):
    // sessions_ và ledger_ luôn sống lâu hơn reports_ (reports_ giữ const& tới 2 sổ).
    SessionRegistry sessions_;
    CashLedger ledger_;
    ShiftReportGenerator reports_;
    bool lastSnapshotSaveFailed_ = false;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_PARKINGLOT_H
