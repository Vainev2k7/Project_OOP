#include "infrastructure/ConsoleNotifier.h"

namespace parking { namespace infra {

namespace {

const char* zoneName(ZoneType zone) {
    switch (zone) {
        case ZoneType::Bicycle:   return "Khu xe đạp";
        case ZoneType::Motorbike: return "Khu xe máy";
        case ZoneType::Car:       return "Khu ô tô";
    }
    return "Khu không rõ";
}

const char* messageOf(const OccupancyAlert& alert) {
    if (alert.isSpaceAvailableAgain()) return "Có chỗ trở lại";
    if (alert.current() == OccupancyLevel::Full) return "Đã đầy";
    return "Sắp đầy";
}

}  // namespace

ConsoleNotifier::ConsoleNotifier(std::ostream& out) : out_(out) {}

void ConsoleNotifier::notify(const OccupancyAlert& alert) {
    out_ << "[THÔNG BÁO] " << zoneName(alert.zone()) << " | " << messageOf(alert)
         << " | còn " << alert.remaining() << " chỗ | " << alert.at().toString() << std::endl;
}

}}  // namespace parking::infra
