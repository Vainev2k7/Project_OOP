#ifndef PARKING_INFRA_REPORT_EXPORTERS_H
#define PARKING_INFRA_REPORT_EXPORTERS_H

#include "AtomicFileWriter.h"
#include "../domain/IReportExporter.h"

#include <filesystem>
#include <ostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace parking {

namespace detail {

inline std::string formatShiftReportText(const ShiftReportData& d) {
    std::ostringstream oss;
    oss << "==================================================\n"
        << (d.mode() == ReportMode::CloseShift
                ? "         BIEN BAN BAN GIAO CA (CHOT CA)\n"
                : "         BAO CAO CA TAM THOI (XEM GIUA CA)\n")
        << "==================================================\n"
        << "Tu thoi diem : " << d.shiftStart().toString() << "\n"
        << "Den thoi diem: " << d.shiftEnd().toString() << "\n"
        << "--------------------------------------------------\n"
        << "[1] LUU LUONG & TON BAI\n"
        << "  Ton dau ca          : " << d.carriedOver() << "\n"
        << "  Luot vao trong ca   : " << d.entries() << "\n"
        << "  Luot ra trong ca    : " << d.exits() << "\n"
        << "  Con lai cuoi ca     : " << d.remainingTotal() << "\n"
        << "    - Khu xe dap      : " << d.remainingInZone(ZoneType::Bicycle) << "\n"
        << "    - Khu xe may      : " << d.remainingInZone(ZoneType::Motorbike) << "\n"
        << "    - Khu o to        : " << d.remainingInZone(ZoneType::Car) << "\n"
        << "--------------------------------------------------\n"
        << "[2] DOANH THU (VND)\n"
        << "  Thu tai cong        : " << d.gateRevenue().vnd() << "\n"
        << "  Thu tai quan ly     : " << d.managementRevenue().vnd() << "\n"
        << "  Tong doanh thu      : " << d.totalRevenue().vnd() << "\n"
        << "--------------------------------------------------\n"
        << "[3] CHI TIET LUOT RA & NGOAI LE\n"
        << "  Ra binh thuong      : " << d.normalExits() << "\n"
        << "  Mat the luot        : " << d.lostTicketCardExits() << "\n"
        << "  Mat the thang       : " << d.lostMonthlyPassExits() << "\n"
        << "  Nham bien so        : " << d.plateTypoExits() << "\n"
        << "  Tong ngoai le       : " << d.totalExceptionExits() << "\n"
        << "==================================================\n";
    return oss.str();
}

inline std::string formatShiftReportCsv(const ShiftReportData& d) {
    std::ostringstream oss;
    oss << "shift_start,shift_end,mode,"
        << "carried_over,entries,exits,remaining_total,"
        << "remaining_bicycle,remaining_motorbike,remaining_car,"
        << "gate_revenue,management_revenue,total_revenue,"
        << "normal_exits,lost_ticket_exits,lost_monthly_pass_exits,plate_typo_exits\n";
    oss << d.shiftStart().toString() << ","
        << d.shiftEnd().toString() << ","
        << (d.mode() == ReportMode::CloseShift ? "CloseShift" : "Preview") << ","
        << d.carriedOver() << ","
        << d.entries() << ","
        << d.exits() << ","
        << d.remainingTotal() << ","
        << d.remainingInZone(ZoneType::Bicycle) << ","
        << d.remainingInZone(ZoneType::Motorbike) << ","
        << d.remainingInZone(ZoneType::Car) << ","
        << d.gateRevenue().vnd() << ","
        << d.managementRevenue().vnd() << ","
        << d.totalRevenue().vnd() << ","
        << d.normalExits() << ","
        << d.lostTicketCardExits() << ","
        << d.lostMonthlyPassExits() << ","
        << d.plateTypoExits() << "\n";
    return oss.str();
}

} // namespace detail

// 1. Xuat ra man hinh / luong std::ostream
class ConsoleReportExporter final : public IReportExporter {
public:
    explicit ConsoleReportExporter(std::ostream& out) : out_(out) {}

    void exportReport(const ShiftReportData& data) override {
        out_ << detail::formatShiftReportText(data);
        if (!out_) {
            throw std::runtime_error("ConsoleReportExporter: loi ghi ra luong xuat");
        }
    }

private:
    std::ostream& out_;
};

// 2. Xuat tep .txt qua AtomicFileWriter (CreateNewOnly - cam ghi de)
class TextFileExporter final : public IReportExporter {
public:
    explicit TextFileExporter(std::filesystem::path targetPath)
        : targetPath_(std::move(targetPath)) {}

    void exportReport(const ShiftReportData& data) override {
        AtomicFileWriter writer(targetPath_, WriteMode::CreateNewOnly);
        writer.write(detail::formatShiftReportText(data));
        writer.commit();
    }

private:
    std::filesystem::path targetPath_;
};

// 3. Xuat tep .csv qua AtomicFileWriter (CreateNewOnly - cam ghi de)
class CsvReportExporter final : public IReportExporter {
public:
    explicit CsvReportExporter(std::filesystem::path targetPath)
        : targetPath_(std::move(targetPath)) {}

    void exportReport(const ShiftReportData& data) override {
        AtomicFileWriter writer(targetPath_, WriteMode::CreateNewOnly);
        writer.write(detail::formatShiftReportCsv(data));
        writer.commit();
    }

private:
    std::filesystem::path targetPath_;
};

// 4. Fake cho unit test: luu bao cao vao RAM
class MemoryReportExporter final : public IReportExporter {
public:
    void exportReport(const ShiftReportData& data) override {
        exported_.push_back(data);
    }

    const std::vector<ShiftReportData>& exported() const { return exported_; }
    std::size_t callCount() const { return exported_.size(); }

private:
    std::vector<ShiftReportData> exported_;
};

// 5. Fake cho unit test: luon nem loi de kiem tra bao toan so sach
class FailingReportExporter final : public IReportExporter {
public:
    explicit FailingReportExporter(std::string message = "Gia lap loi xuat bao cao")
        : message_(std::move(message)) {}

    void exportReport(const ShiftReportData&) override {
        throw std::runtime_error(message_);
    }

private:
    std::string message_;
};

} // namespace parking

#endif // PARKING_INFRA_REPORT_EXPORTERS_H
