#ifndef PARKING_DOMAIN_OCCUPANCY_ALERT_H
#define PARKING_DOMAIN_OCCUPANCY_ALERT_H

#include "domain/common/Types.h"
#include "domain/value/DateTime.h"

namespace parking {

// CAM KẾT: previous_ != current_; 0 <= occupied_ <= capacity_; capacity_ > 0;
// current_ == Full <=> remaining() == 0. Chỉ ZoneOccupancyMonitor tạo khi mức thực sự đổi.
class OccupancyAlert {
public:
    OccupancyAlert(ZoneType zone, OccupancyLevel previous, OccupancyLevel current,
                   int occupied, int capacity, DateTime at);   // ném DomainError nếu sai

    ZoneType       zone() const noexcept;
    OccupancyLevel previous() const noexcept;
    OccupancyLevel current() const noexcept;
    int            occupied() const noexcept;
    int            capacity() const noexcept;
    int            remaining() const noexcept;
    DateTime       at() const;
    bool           isSpaceAvailableAgain() const noexcept;    // previous == Full, current != Full

private:
    ZoneType       zone_;
    OccupancyLevel previous_, current_;
    int            occupied_, capacity_;
    DateTime       at_;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_OCCUPANCY_ALERT_H
