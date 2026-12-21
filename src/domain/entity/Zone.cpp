#include "domain/entity/Zone.h"

#include "domain/common/DomainError.h"

namespace parking {

std::string zoneName(ZoneKind kind) {
    switch (kind) {
        case ZoneKind::Bicycle: return "Xe đạp";
        case ZoneKind::Motorbike: return "Xe máy";
        case ZoneKind::Car: return "Ô tô";
    }
    return "?";
}

std::string levelName(OccupancyLevel level) {
    switch (level) {
        case OccupancyLevel::Normal: return "Bình thường";
        case OccupancyLevel::NearFull: return "Sắp đầy";
        case OccupancyLevel::Full: return "Đã đầy";
    }
    return "?";
}

namespace {
void requireValid(int capacity, int threshold, int occupied) {
    if (capacity <= 0) throw DomainError("Sức chứa phân khu phải > 0");
    if (threshold <= 0 || threshold >= capacity)
        throw DomainError("Ngưỡng sắp đầy phải trong khoảng (0, sức chứa)");
    if (occupied < 0 || occupied > capacity)
        throw DomainError("Số xe đang đỗ phải trong khoảng [0, sức chứa]");
}
}  // namespace

Zone::Zone(ZoneKind kind, int capacity, int nearFullThreshold, int occupied)
    : kind_(kind), capacity_(capacity), nearFullThreshold_(nearFullThreshold), occupied_(occupied) {
    requireValid(capacity, nearFullThreshold, occupied);
}

OccupancyLevel Zone::level() const {
    if (available() == 0) return OccupancyLevel::Full;
    if (available() <= nearFullThreshold_) return OccupancyLevel::NearFull;
    return OccupancyLevel::Normal;
}

void Zone::occupy() {
    if (occupied_ >= capacity_) throw DomainError("Phân khu " + zoneName(kind_) + " đã hết chỗ");
    ++occupied_;
}

void Zone::release() {
    if (occupied_ <= 0) throw DomainError("Phân khu " + zoneName(kind_) + " không có xe để trả chỗ");
    --occupied_;
}

void Zone::changeCapacity(int newCapacity) { reconfigure(newCapacity, nearFullThreshold_); }

void Zone::changeThreshold(int newThreshold) { reconfigure(capacity_, newThreshold); }

void Zone::reconfigure(int newCapacity, int newThreshold) {
    if (newCapacity < occupied_)
        throw DomainError("Không thể giảm sức chứa dưới số xe đang đỗ");
    requireValid(newCapacity, newThreshold, occupied_);
    capacity_ = newCapacity;
    nearFullThreshold_ = newThreshold;
}

void Zone::restoreState(int capacity, int nearFullThreshold, int occupied) {
    requireValid(capacity, nearFullThreshold, occupied);
    capacity_ = capacity;
    nearFullThreshold_ = nearFullThreshold;
    occupied_ = occupied;
}

}  // namespace parking
