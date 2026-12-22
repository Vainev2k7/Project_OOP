#include "presentation/ConsoleUI.h"

#include "domain/common/DomainError.h"

#include <exception>
#include <memory>
#include <string>

namespace parking::ui {

namespace {
const char* levelText(OccupancyLevel l) {
    switch (l) {
        case OccupancyLevel::Normal: return "Còn chỗ";
        case OccupancyLevel::NearFull: return "Sắp đầy";
        case OccupancyLevel::Full: return "Đầy";
    }
    return "?";
}

bool readInt(std::istream& in, int& v) {
    if (in >> v) return true;
    if (in.eof()) return false;
    in.clear();
    std::string discard;
    std::getline(in, discard);
    v = -1;  // giá trị rác -> lõi nghiệp vụ sẽ từ chối
    return true;
}
}  // namespace

int ConsoleUI::run() {
    out_ << "=== BÃI GỬI XE TRƯỜNG HỌC ===\n";
    std::string cmd;
    while (true) {
        out_ << "\nMenu:\n"
             << "  1. Xe vào bãi\n"
             << "  2. Xe ra (báo giá -> xác nhận thu tiền)\n"
             << "  3. Ra ngoại lệ (mất thẻ / nhầm biển số)\n"
             << "  4. Tạm giữ xe: lập / gỡ / xem (YC2)\n"
             << "  5. Rà soát xe qua đêm (YC1)\n"
             << "  6. Thẻ tháng: đăng ký / gia hạn / báo mất\n"
             << "  7. Bảng mức lấp đầy các phân khu (YC4)\n"
             << "  8. Cấu hình phân khu & điều tiết\n"
             << "  9. Đổi biểu phí\n"
             << "  10. Báo cáo bàn giao ca (YC3)\n"
             << "  11. Lưu trạng thái bãi ra tệp\n"
             << "  0. Thoát\n> ";
        if (!(in_ >> cmd) || cmd == "0") {
            break;
        }
        try {
            if (cmd == "1") {
                handleEntry();
            } else if (cmd == "2") {
                handleNormalExit();
            } else if (cmd == "3") {
                handleExceptionExit();
            } else if (cmd == "4") {
                handleHolds();
            } else if (cmd == "5") {
                handleOvernightScan();
            } else if (cmd == "6") {
                handleMonthlyPass();
            } else if (cmd == "7") {
                showDashboard();
            } else if (cmd == "8") {
                handleZoneSettings();
            } else if (cmd == "9") {
                handleFeeUpdate();
            } else if (cmd == "10") {
                handleShiftReport();
            } else if (cmd == "11") {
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


void ConsoleUI::showDashboard() {
    for (ZoneKind k : {ZoneKind::Bicycle, ZoneKind::Motorbike, ZoneKind::Car}) {
        const Zone& z = lot_.zone(k);
        out_ << "  " << zoneName(k) << ": " << z.occupied() << '/' << z.capacity() << " (còn " << z.available()
             << ") - " << levelText(z.level()) << '\n';
    }
    out_ << "  Điều tiết xe máy sang khu ô tô: " << (lot_.overflowEnabled() ? "BẬT" : "TẮT") << '\n';
}

void ConsoleUI::handleMonthlyPass() {
    out_ << "(1: Đăng ký mới, 2: Gia hạn, 3: Báo mất thẻ): ";
    std::string choice;
    if (!(in_ >> choice)) return;
    if (choice != "1" && choice != "2" && choice != "3") {
        out_ << "Lựa chọn không hợp lệ.\n";
        return;
    }
    out_ << (choice == "1" ? "Nhập biển số: " : "Nhập mã thẻ (vd MP-0001): ");
    std::string arg;
    if (!(in_ >> arg)) return;

    const MonthlyPass& p = choice == "1" ? lot_.registerMonthlyPass(arg)
                           : choice == "2" ? lot_.renewMonthlyPass(arg)
                                           : lot_.reportLostMonthlyPass(arg);
    out_ << "Thẻ " << p.code() << " (" << p.plate() << ") hiệu lực đến " << p.validTo().toString() << '\n';
    if (lot_.lastSnapshotSaveFailed()) out_ << "Cảnh báo: Ghi bản chụp trạng thái thất bại.\n";
}

void ConsoleUI::handleZoneSettings() {
    out_ << "(1: Đổi sức chứa, 2: Đổi ngưỡng sắp đầy, 3: Bật/tắt điều tiết xe máy->ô tô): ";
    std::string choice;
    if (!(in_ >> choice)) return;
    if (choice == "3") {
        lot_.setOverflowMotorbikeToCar(!lot_.overflowEnabled());
        out_ << "Điều tiết xe máy sang khu ô tô: " << (lot_.overflowEnabled() ? "BẬT" : "TẮT") << '\n';
        return;
    }
    if (choice != "1" && choice != "2") {
        out_ << "Lựa chọn không hợp lệ.\n";
        return;
    }
    int zoneIdx = 0, value = 0;
    out_ << "Khu (0: Xe đạp, 1: Xe máy, 2: Ô tô): ";
    if (!readInt(in_, zoneIdx)) return;
    out_ << "Giá trị mới: ";
    if (!readInt(in_, value)) return;
    if (zoneIdx < 0 || zoneIdx > 2) {
        out_ << "Khu không hợp lệ.\n";
        return;
    }
    const ZoneKind kind = static_cast<ZoneKind>(zoneIdx);
    if (choice == "1") {
        lot_.changeZoneCapacity(kind, value);
    } else {
        lot_.changeZoneThreshold(kind, value);
    }
    out_ << "Đã cập nhật.\n";
    showDashboard();
}

void ConsoleUI::handlePersist() {
    if (lot_.persist()) {
        out_ << "Đã lưu bản chụp trạng thái bãi xe thành công.\n";
    } else {
        out_ << "Lưu bản chụp thất bại (lastSnapshotSaveFailed = true).\n";
    }
}

// ===== Phần Nguyễn Văn Thiện Quý =====

// Biển số có thể chứa khoảng trắng; "-" nghĩa là không có biển số (xe đạp).
std::string ConsoleUI::askPlate() {
    out_ << "Biển số (nhập \"-\" nếu xe đạp): ";
    std::string plate;
    in_ >> std::ws;
    std::getline(in_, plate);
    return plate == "-" ? std::string() : plate;
}

void ConsoleUI::handleEntry() {
    int type = 0;
    out_ << "Loại xe (0: Xe đạp, 1: Xe máy, 2: Ô tô): ";
    if (!readInt(in_, type)) return;
    if (type < 0 || type > 2) {
        out_ << "Loại xe không hợp lệ.\n";
        return;
    }
    const std::string plate = askPlate();
    out_ << "Mã thẻ tháng (nhập \"-\" nếu gửi bằng thẻ lượt): ";
    std::string pass;
    if (!(in_ >> pass)) return;
    const ParkingSession& s = lot_.enterVehicle(static_cast<VehicleType>(type), plate, pass == "-" ? "" : pass);
    out_ << "Đã nhận xe. Lượt #" << s.id() << ", thẻ " << s.cardCode() << ", khu " << zoneName(s.zoneType()) << '\n';
    if (lot_.lastSnapshotSaveFailed()) out_ << "Cảnh báo: Ghi bản chụp trạng thái thất bại.\n";
}

void ConsoleUI::payAndConfirm(const ExitQuote& q) {
    out_ << "Phí gửi: " << q.baseFee().vnd() << "đ | Qua đêm (" << q.nights() << "): " << q.overnightFee().vnd()
         << "đ | Phạt: " << q.penalty().vnd() << "đ | TỔNG: " << q.total().vnd() << "đ\n"
         << "Xác nhận đã thu tiền và cho xe ra? (1: Có, 0: Không): ";
    std::string yes;
    if (!(in_ >> yes) || yes != "1") {
        out_ << "Đã hủy, lượt gửi vẫn mở.\n";
        return;
    }
    lot_.confirmExit(q);
    out_ << "Đã cho xe ra.\n";
    if (lot_.lastSnapshotSaveFailed()) out_ << "Cảnh báo: Ghi bản chụp trạng thái thất bại.\n";
}

namespace {
// Mã thẻ tháng luôn bắt đầu bằng "MP-".
CardKind kindOfCode(const std::string& code) {
    return code.rfind("MP-", 0) == 0 ? CardKind::MonthlyPass : CardKind::Ticket;
}
}  // namespace

void ConsoleUI::handleNormalExit() {
    out_ << "Mã thẻ (TC-xxx hoặc MP-xxxx): ";
    std::string code;
    if (!(in_ >> code)) return;
    const std::string plate = askPlate();
    payAndConfirm(lot_.quoteNormalExit(kindOfCode(code), code, plate));
}

void ConsoleUI::handleExceptionExit() {
    int reason = 0;
    out_ << "Lý do (1: Mất thẻ lượt, 2: Mất thẻ tháng khi xe trong bãi, 3: Nhầm biển số): ";
    if (!readInt(in_, reason)) return;
    if (reason < 1 || reason > 3) {
        out_ << "Lý do không hợp lệ.\n";
        return;
    }
    out_ << "Mã thẻ (nhập \"-\" nếu không biết mã): ";
    std::string code;
    if (!(in_ >> code)) return;
    if (code == "-") code.clear();
    const std::string plate = askPlate();
    payAndConfirm(lot_.quoteExceptionExit(static_cast<ExitReason>(reason), kindOfCode(code), code, plate));
}

void ConsoleUI::handleHolds() {
    out_ << "(1: Lập lệnh, 2: Gỡ lệnh, 3: Xem lệnh đang hiệu lực): ";
    std::string choice;
    if (!(in_ >> choice)) return;
    if (choice == "3") {
        for (const SecurityHold* h : lot_.activeHolds()) {
            out_ << "  Lượt #" << h->sessionId() << " - " << h->reason() << " (" << h->createdBy() << ", "
                 << h->createdAt().toString() << ")\n";
        }
        return;
    }
    if (choice != "1" && choice != "2") {
        out_ << "Lựa chọn không hợp lệ.\n";
        return;
    }
    int id = 0;
    out_ << "Mã lượt gửi (xem ở lúc xe vào): ";
    if (!readInt(in_, id)) return;
    std::string who, note;
    out_ << "Người thực hiện: ";
    in_ >> std::ws;
    std::getline(in_, who);
    out_ << (choice == "1" ? "Lý do: " : "Ghi chú gỡ lệnh: ");
    std::getline(in_, note);
    const SessionId sid = id < 0 ? 0 : static_cast<SessionId>(id);
    if (choice == "1") {
        lot_.placeHold(sid, note, who);
    } else {
        lot_.liftHold(sid, who, note);
    }
    out_ << "Đã cập nhật lệnh tạm giữ.\n";
}

// ===== Phần Trần Gia Huy =====

void ConsoleUI::handleOvernightScan() {
    const auto items = lot_.scanOvernight();
    if (items.empty()) {
        out_ << "Không có xe nào qua đêm.\n";
        return;
    }
    for (const OvernightItem& it : items) {
        out_ << "  Lượt #" << it.sessionId << " | thẻ " << it.cardCode << " | "
             << (it.plate.has_value() ? it.plate->value() : std::string("(xe đạp)")) << " | khu "
             << zoneName(it.zoneType) << " | vào " << it.entryTime.toString() << " | " << it.nights << " đêm\n";
    }
}

void ConsoleUI::handleFeeUpdate() {
    FeeScheduleSpec spec;
    const struct { const char* label; Money* value; } fields[] = {
        {"Thẻ lượt xe đạp", &spec.bicycleFee},   {"Thẻ lượt xe máy", &spec.motorbikeFee},
        {"Thẻ lượt ô tô", &spec.carFee},         {"Thẻ tháng", &spec.monthlyFee},
        {"Phí qua đêm", &spec.overnightFee},     {"Phạt mất thẻ", &spec.lostCardPenalty},
        {"Cấp lại thẻ tháng", &spec.reissueFee}};
    for (const auto& f : fields) {
        int vnd = 0;
        out_ << f.label << " (đ): ";
        if (!readInt(in_, vnd)) return;
        *f.value = Money(vnd);  // số âm hoặc nhập rác bị Money từ chối
    }
    lot_.updateFeeSchedule(spec);
    out_ << "Đã áp dụng biểu phí phiên bản " << lot_.currentFeeSchedule().version()
         << " cho các xe vào từ bây giờ.\n";
}

}  // namespace parking::ui
