#include "domain/entity/Zone.h"

#include "domain/common/DomainError.h"

namespace parking {

namespace {
// Kiểm tra bộ (sức chứa, ngưỡng) so với số xe đang đỗ; không đổi trạng thái.
void validateConfig(int capacity, int threshold, int occupied) {
    if (capacity <= 0) throw DomainError("Sức chứa phải lớn hơn 0");
    if (threshold <= 0) throw DomainError("Ngưỡng sắp đầy phải lớn hơn 0");
    if (threshold >= capacity) throw DomainError("Ngưỡng sắp đầy phải nhỏ hơn sức chứa");
    if (capacity < occupied) throw DomainError("Sức chứa mới nhỏ hơn số xe đang đỗ");
}
}  // namespace

Zone::Zone(ZoneType type, int capacity, int nearFullThreshold)
    : type_(type), capacity_(capacity), occupied_(0), nearFullThreshold_(nearFullThreshold) {
    validateConfig(capacity, nearFullThreshold, 0);
}

ZoneType Zone::type() const noexcept            { return type_; }
int      Zone::capacity() const noexcept        { return capacity_; }
int      Zone::occupied() const noexcept        { return occupied_; }
int      Zone::available() const noexcept       { return capacity_ - occupied_; }
int      Zone::nearFullThreshold() const noexcept { return nearFullThreshold_; }
bool     Zone::hasSpace() const noexcept        { return occupied_ < capacity_; }

OccupancyLevel Zone::level() const noexcept {
    const int free = available();
    if (free == 0) return OccupancyLevel::Full;
    if (free <= nearFullThreshold_) return OccupancyLevel::NearFull;
    return OccupancyLevel::Normal;
}

void Zone::occupy() {
    if (!hasSpace()) throw DomainError("Phân khu đã đầy");
    ++occupied_;
}

void Zone::release() {
    if (occupied_ == 0) throw DomainError("Phân khu không có xe để trả chỗ");
    --occupied_;
}

void Zone::changeCapacity(int newCapacity) {
    validateConfig(newCapacity, nearFullThreshold_, occupied_);
    capacity_ = newCapacity;
}

void Zone::changeThreshold(int newThreshold) {
    validateConfig(capacity_, newThreshold, occupied_);
    nearFullThreshold_ = newThreshold;
}

void Zone::reconfigure(int newCapacity, int newThreshold) {
    validateConfig(newCapacity, newThreshold, occupied_);
    capacity_ = newCapacity;
    nearFullThreshold_ = newThreshold;
}

}  // namespace parking
