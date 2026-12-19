#ifndef PARKING_DOMAIN_OCCUPANCYALERT_H
#define PARKING_DOMAIN_OCCUPANCYALERT_H

#include <string>

#include "domain/entity/Zone.h"
#include "domain/value/DateTime.h"

namespace parking {

// CAM KẾT (Value object, bất biến): prevLevel != newLevel; capacity > 0; 0 <= occupied <= capacity.
// Chỉ ZoneOccupancyMonitor tạo khi mức lấp đầy thực sự đổi.
class OccupancyAlert {
public:
    OccupancyAlert(ZoneKind zone, OccupancyLevel prevLevel, OccupancyLevel newLevel, int occupied,
                   int capacity, DateTime at);

    ZoneKind zone() const { return zone_; }
    OccupancyLevel prevLevel() const { return prev_; }
    OccupancyLevel newLevel() const { return new_; }
    int occupied() const { return occupied_; }
    int capacity() const { return capacity_; }
    DateTime at() const { return at_; }

    std::string describe() const;  // nội dung hiển thị cho người dùng (tiếng Việt)

    bool operator==(const OccupancyAlert& o) const;
    bool operator!=(const OccupancyAlert& o) const { return !(*this == o); }

private:
    ZoneKind zone_;
    OccupancyLevel prev_;
    OccupancyLevel new_;
    int occupied_;
    int capacity_;
    DateTime at_;
};

}  // namespace parking

#endif
