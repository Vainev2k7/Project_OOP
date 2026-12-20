#include "presentation/ConsoleUI.h"

#include "domain/common/DomainError.h"

#include <exception>
#include <memory>
#include <string>

namespace parking::ui {

int ConsoleUI::run() {
    out_ << "=== BÃI GỬI XE TRƯỜNG HỌC ===\n";
    std::string cmd;
    while (true) {
        out_ << "\nMenu:\n"
             << "  1. Báo cáo bàn giao ca (YC3 - Xem giữa ca / Chốt ca)\n"
             << "  2. Ghi nhận khoản thu (demo sổ quỹ & lưu tệp MC2)\n"
             << "  3. Lưu trạng thái bãi ra tệp (persist)\n"
             << "  0. Thoát\n> ";
        if (!(in_ >> cmd) || cmd == "0") {
            break;
        }
        try {
            if (cmd == "1") {
                handleShiftReport();
            } else if (cmd == "2") {
                handleRecordCashDemo();
            } else if (cmd == "3") {
                handlePersist();
            } else {
                out_ << "Lệnh không hợp lệ: " << cmd << '\n';
            }
        } catch (const DomainError& e) {
            out_ << "Bị từ chối: " << e.what() << '\n';
        } catch (const std::exception& e) {
            out_ << "Lỗi hệ thống: " << e.what() << '\n';
        }
    }
    return 0;
}

void ConsoleUI::handleShiftReport() {
    if (!exporterFactory_) {
        out_ << "Chưa cấu hình bộ xuất báo cáo.\n";
        return;
    }

    out_ << "Chọn chế độ báo cáo (1: Xem giữa ca [Preview], 2: Chốt ca [CloseShift]): ";
    std::string modeChoice;
    if (!(in_ >> modeChoice)) {
        return;
    }
    ReportMode mode = ReportMode::Preview;
    if (modeChoice == "1") {
        mode = ReportMode::Preview;
    } else if (modeChoice == "2") {
        mode = ReportMode::CloseShift;
    } else {
        out_ << "Chế độ không hợp lệ.\n";
        return;
    }

    out_ << "Chọn định dạng xuất (1: Màn hình, 2: Tệp .txt, 3: Tệp .csv): ";
    std::string formatChoice;
    if (!(in_ >> formatChoice)) {
        return;
    }

    ExportTarget target = ExportTarget::Console;
    std::string filePath;
    if (formatChoice == "1") {
        target = ExportTarget::Console;
    } else if (formatChoice == "2") {
        target = ExportTarget::TextFile;
        out_ << "Nhập đường dẫn tệp .txt (vd: data/shift_report.txt): ";
        if (!(in_ >> filePath)) return;
    } else if (formatChoice == "3") {
        target = ExportTarget::CsvFile;
        out_ << "Nhập đường dẫn tệp .csv (vd: data/shift_report.csv): ";
        if (!(in_ >> filePath)) return;
    } else {
        out_ << "Định dạng xuất không hợp lệ.\n";
        return;
    }

    std::unique_ptr<IReportExporter> exporter = exporterFactory_(target, filePath);
    lot_.exportShiftReport(mode, *exporter);

    if (target != ExportTarget::Console) {
        out_ << "Đã xuất báo cáo thành công tới: " << filePath << '\n';
    }
    if (mode == ReportMode::CloseShift) {
        out_ << "Đã chốt ca thành công. Mốc ca mới: " << lot_.currentShiftStart().toString() << '\n';
        if (lot_.lastSnapshotSaveFailed()) {
            out_ << "Cảnh báo: Không thể lưu bản chụp trạng thái mới nhất.\n";
        }
    }
}

void ConsoleUI::handleRecordCashDemo() {
    out_ << "Loại thu (1: Thu tại cổng - Vé lượt, 2: Thu tại quản lý - Thẻ tháng): ";
    std::string kind;
    if (!(in_ >> kind)) {
        return;
    }

    out_ << "Nhập số tiền (VND): ";
    long long vnd = 0;
    if (!(in_ >> vnd)) {
        in_.clear();
        std::string discard;
        std::getline(in_, discard);
        out_ << "Số tiền nhập vào không phải số nguyên.\n";
        return;
    }

    if (kind == "1") {
        lot_.recordGateCash(CashCategory::TicketFee, Money(vnd));
    } else if (kind == "2") {
        lot_.recordPassCash(CashCategory::MonthlyPassRegister, Money(vnd));
    } else {
        out_ << "Loại thu không hợp lệ.\n";
        return;
    }

    out_ << "Đã ghi nhận khoản thu " << vnd << "đ. Tổng số bút toán: "
         << lot_.cashLedger().size() << '\n';
    if (lot_.lastSnapshotSaveFailed()) {
        out_ << "Cảnh báo: Ghi bản chụp trạng thái thất bại.\n";
    }
}

void ConsoleUI::handlePersist() {
    if (lot_.persist()) {
        out_ << "Đã lưu bản chụp trạng thái bãi xe thành công.\n";
    } else {
        out_ << "Lưu bản chụp thất bại (lastSnapshotSaveFailed = true).\n";
    }
}

}  // namespace parking::ui
