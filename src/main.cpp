// Điểm DUY NHẤT tạo hạ tầng thật và tiêm vào Domain & UI. Không đặt logic nghiệp vụ ở đây.
#include "domain/ParkingLot.h"
#include "infrastructure/ConsoleNotifier.h"
#include "infrastructure/FileStorage.h"
#include "infrastructure/ReportExporters.h"
#include "infrastructure/SystemClock.h"
#include "presentation/ConsoleUI.h"

#include <exception>
#include <filesystem>
#include <iostream>
#include <memory>
#include <string>

int main() {
    // Thứ tự tạo: hạ tầng -> ParkingLot -> UI. Hủy ngược lại (UI -> lot -> hạ tầng).
    std::filesystem::create_directories("data");

    parking::infra::SystemClock clock;
    parking::infra::FileStorage storage("data/lot_state.dat", "data/events.log");
    parking::infra::ConsoleNotifier notifier(std::cerr);

    parking::ParkingLot lot(clock, storage, notifier);
    try {
        if (lot.loadFromStorage()) {
            std::cout << "Đã khôi phục dữ liệu từ data/lot_state.dat.\n";
        }
    } catch (const std::exception& e) {
        std::cerr << "Cảnh báo: Không thể nạp bản chụp cũ (" << e.what()
                  << "). Khởi động với trạng thái trống.\n";
    }

    parking::ui::ExporterFactory exporterFactory =
        [](parking::ui::ExportTarget target,
           const std::string& path) -> std::unique_ptr<parking::IReportExporter> {
        switch (target) {
        case parking::ui::ExportTarget::Console:
            return std::make_unique<parking::infra::ConsoleReportExporter>(std::cout);
        case parking::ui::ExportTarget::TextFile:
            return std::make_unique<parking::infra::TextFileExporter>(path);
        case parking::ui::ExportTarget::CsvFile:
            return std::make_unique<parking::infra::CsvReportExporter>(path);
        }
        return std::make_unique<parking::infra::ConsoleReportExporter>(std::cout);
    };

    parking::ui::ConsoleUI ui(lot, std::cin, std::cout, std::move(exporterFactory));
    return ui.run();
}
