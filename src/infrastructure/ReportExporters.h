#ifndef PARKING_INFRA_REPORT_EXPORTERS_H
#define PARKING_INFRA_REPORT_EXPORTERS_H

#include "domain/port/IReportExporter.h"
#include "infrastructure/AtomicFileWriter.h"
#include "infrastructure/IoError.h"
#include "infrastructure/ReportFormat.h"

#include <filesystem>
#include <ostream>
#include <sstream>
#include <string>
#include <utility>

namespace parking::infra {

namespace detail {

inline std::string formatShiftReportText(const parking::ShiftReportData& d) {
    std::ostringstream oss;
    oss << "==================================================\n"
        << (d.mode() == parking::ReportMode::CloseShift
                ? " BIEN BAN BAN GIAO CA (CHOT CA)\n"
                : " BAO CAO CA TAM THOI (XEM GIUA CA)\n")
        << "==================================================\n"
        << "Tu thoi diem : " << d.shiftStart().toString() << "\n"
        << "Den thoi diem: " << d.shiftEnd().toString() << "\n"
        << "--------------------------------------------------\n"
        << "[1] LUU LUONG & TON BAI\n"
        << " Ton dau ca        : " << d.carriedOver() << "\n"
        << " Luot vao trong ca : " << d.entries() << "\n"
        << " Luot ra trong ca  : " << d.exits() << "\n"
        << " Con lai cuoi ca   : " << d.remainingTotal() << "\n"
        << "  - Khu xe dap     : " << d.remainingInZone(parking::ZoneType::Bicycle) << "\n"
        << "  - Khu xe may     : " << d.remainingInZone(parking::ZoneType::Motorbike) << "\n"
        << "  - Khu o to       : " << d.remainingInZone(parking::ZoneType::Car) << "\n"
        << "--------------------------------------------------\n"
        << "[2] DOANH THU (VND)\n"
        << " Thu tai cong      : " << d.gateRevenue().vnd() << "\n"
        << " Thu tai quan ly   : " << d.managementRevenue().vnd() << "\n"
        << " Tong doanh thu    : " << d.totalRevenue().vnd() << "\n"
        << "--------------------------------------------------\n"
        << "[3] CHI TIET LUOT RA & NGOAI LE\n"
        << " Ra binh thuong    : " << d.normalExits() << "\n"
        << " Mat the luot      : " << d.lostTicketCardExits() << "\n"
        << " Mat the thang     : " << d.lostMonthlyPassExits() << "\n"
        << " Nham bien so      : " << d.plateTypoExits() << "\n"
        << " Tong ngoai le     : " << d.totalExceptionExits() << "\n"
        << "==================================================\n";
    return oss.str();
}

inline std::string formatShiftReportCsv(const parking::ShiftReportData& d) {
    std::ostringstream oss;
    oss << "shift_start,shift_end,mode,"
        << "carried_over,entries,exits,remaining_total,"
        << "remaining_bicycle,remaining_motorbike,remaining_car,"
        << "gate_revenue,management_revenue,total_revenue,"
        << "normal_exits,lost_ticket_exits,lost_monthly_pass_exits,plate_typo_exits\n";
    oss << d.shiftStart().toString() << ","
        << d.shiftEnd().toString() << ","
        << (d.mode() == parking::ReportMode::CloseShift ? "CloseShift" : "Preview") << ","
        << d.carriedOver() << ","
        << d.entries() << ","
        << d.exits() << ","
        << d.remainingTotal() << ","
        << d.remainingInZone(parking::ZoneType::Bicycle) << ","
        << d.remainingInZone(parking::ZoneType::Motorbike) << ","
        << d.remainingInZone(parking::ZoneType::Car) << ","
        << d.gateRevenue().vnd() << ","
        << d.managementRevenue().vnd() << ","
        << d.totalRevenue().vnd() << ","
        << d.normalExits() << ","
        << d.lostTicketCardExits() << ","
        << d.lostMonthlyPassExits() << ","
        << d.plateTypoExits() << "\n";
    return oss.str();
}

}  // namespace detail

// CAM KẾT:
// - Xuất báo cáo ra luồng std::ostream (màn hình); ném IoError nếu luồng gặp lỗi.
class ConsoleReportExporter final : public parking::IReportExporter {
public:
    explicit ConsoleReportExporter(std::ostream& out) : out_(out) {}

    void exportReport(const parking::ShiftReportData& data) override {
        out_ << detail::formatShiftReportText(data);
        if (!out_) {
            throw IoError("ConsoleReportExporter: lỗi ghi ra luồng xuất");
        }
    }

private:
    std::ostream& out_;
};

// CAM KẾT:
// - Xuất báo cáo tệp .txt qua AtomicFileWriter (OverwriteMode::RejectIfExists — cấm ghi đè).
class TextFileExporter final : public parking::IReportExporter {
public:
    explicit TextFileExporter(std::filesystem::path targetPath)
        : targetPath_(std::move(targetPath)) {}

    void exportReport(const parking::ShiftReportData& data) override {
        AtomicFileWriter writer(targetPath_, OverwriteMode::RejectIfExists);
        writer.write(detail::formatShiftReportText(data));
        writer.commit();
    }

private:
    std::filesystem::path targetPath_;
};

// CAM KẾT:
// - Xuất báo cáo tệp .csv qua AtomicFileWriter (OverwriteMode::RejectIfExists — cấm ghi đè).
class CsvReportExporter final : public parking::IReportExporter {
public:
    explicit CsvReportExporter(std::filesystem::path targetPath)
        : targetPath_(std::move(targetPath)) {}

    void exportReport(const parking::ShiftReportData& data) override {
        AtomicFileWriter writer(targetPath_, OverwriteMode::RejectIfExists);
        writer.write(detail::formatShiftReportCsv(data));
        writer.commit();
    }

private:
    std::filesystem::path targetPath_;
};

}  // namespace parking::infra

#endif  // PARKING_INFRA_REPORT_EXPORTERS_H
