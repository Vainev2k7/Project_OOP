// Điểm DUY NHẤT tạo hạ tầng thật và tiêm vào Domain. Không đặt logic nghiệp vụ ở đây.
#include <filesystem>
#include <iostream>

#include "domain/ParkingLot.h"
#include "infrastructure/ConsoleNotifier.h"
#include "infrastructure/FileStorage.h"
#include "infrastructure/SystemClock.h"
#include "presentation/ConsoleUI.h"

int main() {
    // Thứ tự tạo: hạ tầng -> ParkingLot -> UI. Hủy ngược lại (UI -> lot -> hạ tầng).
    std::filesystem::create_directories("data");

    parking::infra::SystemClock clock;
    parking::infra::FileStorage storage("data/lot_state.dat", "data/events.log");
    parking::infra::ConsoleNotifier notifier(std::cerr);

    parking::ParkingLot lot(clock, storage, notifier);
    // TODO: lot.loadFromStorage();

    parking::ui::ConsoleUI ui(lot, std::cin, std::cout);
    return ui.run();
}
