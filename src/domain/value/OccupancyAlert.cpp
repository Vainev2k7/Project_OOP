#include "domain/value/OccupancyAlert.h"

#include "domain/common/DomainError.h"

namespace parking {

namespace {
// Kiểm tra cam kết trước khi gán bất kỳ trường nào.
void validate(OccupancyLevel previous, OccupancyLevel current, int occupied, int capacity) {
    if (previous == current) throw DomainError("Thông báo phải ứng với một lần đổi mức");
    if (capacity <= 0) throw DomainError("Sức chứa phải lớn hơn 0");
    if (occupied < 0 || occupied > capacity) throw DomainError("Số xe đang đỗ không hợp lệ");
    if ((current == OccupancyLevel::Full) != (occupied == capacity)) {
        throw DomainError("Mức Đã đầy chỉ khi không còn chỗ trống");
    }
}
}  // namespace

OccupancyAlert::OccupancyAlert(ZoneType zone, OccupancyLevel previous, OccupancyLevel current,
                               int occupied, int capacity, DateTime at)
    : zone_(zone), previous_(previous), current_(current),
      occupied_(occupied), capacity_(capacity), at_(at) {
    validate(previous, current, occupied, capacity);
}

ZoneType       OccupancyAlert::zone() const noexcept     { return zone_; }
OccupancyLevel OccupancyAlert::previous() const noexcept { return previous_; }
OccupancyLevel OccupancyAlert::current() const noexcept  { return current_; }
int            OccupancyAlert::occupied() const noexcept { return occupied_; }
int            OccupancyAlert::capacity() const noexcept { return capacity_; }
int            OccupancyAlert::remaining() const noexcept { return capacity_ - occupied_; }
DateTime       OccupancyAlert::at() const                { return at_; }

bool OccupancyAlert::isSpaceAvailableAgain() const noexcept {
    return previous_ == OccupancyLevel::Full && current_ != OccupancyLevel::Full;
}

}  // namespace parking
