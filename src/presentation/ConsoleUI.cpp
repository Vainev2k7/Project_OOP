#include "presentation/ConsoleUI.h"

#include <exception>
#include <string>

#include "domain/common/DomainError.h"

namespace parking::ui {

int ConsoleUI::run() {
    out_ << "=== BÃI GỬI XE TRƯỜNG HỌC ===\n";
    std::string cmd;
    while (true) {
        out_ << "\nMenu: (chưa có chức năng - các thành viên thêm vào đây)\n  0. Thoát\n> ";
        if (!(in_ >> cmd) || cmd == "0") break;
        try {
            // TODO: gọi handleXxx tương ứng với lệnh
            out_ << "Lệnh không hợp lệ: " << cmd << '\n';
        } catch (const DomainError& e) {
            out_ << "Bị từ chối: " << e.what() << '\n';
        } catch (const std::exception& e) {
            out_ << "Lỗi hệ thống: " << e.what() << '\n';
        }
    }
    return 0;
}

}  // namespace parking::ui
