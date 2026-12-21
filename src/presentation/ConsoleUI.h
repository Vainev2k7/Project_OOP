#ifndef PARKING_UI_CONSOLEUI_H
#define PARKING_UI_CONSOLEUI_H

#include "domain/ParkingLot.h"
#include "domain/port/IReportExporter.h"

#include <functional>
#include <istream>
#include <memory>
#include <ostream>
#include <string>

namespace parking::ui {

enum class ExportTarget {
    Console,
    TextFile,
    CsvFile
};

// Factory tạo exporter được tiêm từ main.cpp để ConsoleUI không #include tầng infrastructure.
using ExporterFactory =
    std::function<std::unique_ptr<IReportExporter>(ExportTarget target, const std::string& path)>;

// Presentation: CHỈ nhận lệnh và hiển thị. Không tính tiền, không kiểm tra quy tắc nghiệp vụ.
// ConsoleUI là nơi DUY NHẤT bắt DomainError và in thông báo lỗi.
// Mỗi thành viên thêm handler của mình (handleEntry, handleOvernightScan, handleShiftReport...).
class ConsoleUI {
public:
    ConsoleUI(ParkingLot& lot,
              std::istream& in,
              std::ostream& out,
              ExporterFactory exporterFactory = nullptr)
        : lot_(lot),
          in_(in),
          out_(out),
          exporterFactory_(std::move(exporterFactory)) {}

    int run();

private:
    // Phần Nguyễn Văn Thiện Quý (luồng cổng & tạm giữ)
    void handleEntry();
    void handleNormalExit();
    void handleExceptionExit();
    void handleHolds();
    std::string askPlate();
    void payAndConfirm(const ExitQuote& quote);

    // Phần Trần Gia Huy (YC1 & biểu phí)
    void handleOvernightScan();
    void handleFeeUpdate();

    // Phần Trần Hoàng Pho (YC4 & MC2)
    void showDashboard();
    void handleMonthlyPass();
    void handleZoneSettings();

    // Phần Trần Nguyên Phong (YC3 & demo lưu trữ MC2)
    void handleShiftReport();
    void handlePersist();

    ParkingLot& lot_;
    std::istream& in_;
    std::ostream& out_;
    ExporterFactory exporterFactory_;
};

}  // namespace parking::ui

#endif  // PARKING_UI_CONSOLEUI_H
