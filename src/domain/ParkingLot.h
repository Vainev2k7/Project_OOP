#ifndef PARKING_DOMAIN_PARKINGLOT_H
#define PARKING_DOMAIN_PARKINGLOT_H

#include "domain/port/IClock.h"
#include "domain/port/INotifier.h"
#include "domain/port/IStorage.h"

namespace parking {

// CAM KẾT: ParkingLot chỉ ĐIỀU PHỐI (ủy thác cho entity/sổ/policy), không phải God Object.
// Phụ thuộc ngoài được tiêm qua constructor (tham chiếu, không sở hữu, không null).
// THỨ TỰ KHAI BÁO THÀNH VIÊN QUAN TRỌNG: bên quan sát phải khai báo SAU đối tượng bị quan sát
// (C++ hủy ngược thứ tự) -> passes_ trước sessions_ trước holds_/ledger_/monitor_/reports_.
// Mỗi thành viên thêm phương thức của mình vào đây theo bảng phân công trong README.
class ParkingLot {
public:
    ParkingLot(IClock& clock, IStorage& storage, INotifier& notifier);

    DateTime now() const { return clock_.now(); }

private:
    IClock& clock_;
    IStorage& storage_;
    INotifier& notifier_;
};

}  // namespace parking

#endif
