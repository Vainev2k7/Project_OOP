#include "domain/value/OccupancyAlert.h"

#include "domain/common/DomainError.h"

namespace parking {

OccupancyAlert::OccupancyAlert(ZoneKind zone, OccupancyLevel prevLevel, OccupancyLevel newLevel,
                               int occupied, int capacity, DateTime at)
    : zone_(zone), prev_(prevLevel), new_(newLevel), occupied_(occupied), capacity_(capacity), at_(at) {
    if (prev_ == new_) throw DomainError("Cảnh báo phải đi kèm thay đổi mức lấp đầy");
    if (capacity_ <= 0 || occupied_ < 0 || occupied_ > capacity_)
        throw DomainError("Số liệu lấp đầy trong cảnh báo không hợp lệ");
}

std::string OccupancyAlert::describe() const {
    std::string head;
    if (new_ == OccupancyLevel::Full) head = "đã đầy chỗ";
    else if (new_ == OccupancyLevel::NearFull) head = prev_ == OccupancyLevel::Full ? "đã có chỗ trở lại (vẫn sắp đầy)" : "sắp đầy chỗ";
    else head = "đã có chỗ trở lại";
    return "Phân khu " + zoneName(zone_) + " " + head + ": " + levelName(prev_) + " -> " + levelName(new_) +
           " (" + std::to_string(occupied_) + "/" + std::to_string(capacity_) + " xe)";
}

bool OccupancyAlert::operator==(const OccupancyAlert& o) const {
    return zone_ == o.zone_ && prev_ == o.prev_ && new_ == o.new_ && occupied_ == o.occupied_ &&
           capacity_ == o.capacity_ && at_ == o.at_;
}

}  // namespace parking
