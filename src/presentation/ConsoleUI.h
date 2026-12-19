#ifndef PARKING_UI_CONSOLEUI_H
#define PARKING_UI_CONSOLEUI_H

#include <istream>
#include <ostream>

#include "domain/ParkingLot.h"

namespace parking::ui {

// Presentation: CHỈ nhận lệnh và hiển thị. Không tính tiền, không kiểm tra quy tắc nghiệp vụ.
// ConsoleUI là nơi DUY NHẤT bắt DomainError và in thông báo lỗi.
// Mỗi thành viên thêm handler của mình (handleEntry, handleOvernightScan, handleShiftReport...).
class ConsoleUI {
public:
    ConsoleUI(ParkingLot& lot, std::istream& in, std::ostream& out)
        : lot_(lot), in_(in), out_(out) {}

    int run();

private:
    ParkingLot& lot_;
    std::istream& in_;
    std::ostream& out_;
};

}  // namespace parking::ui

#endif
