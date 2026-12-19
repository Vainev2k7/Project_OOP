#ifndef PARKING_DOMAIN_ZONE_H
#define PARKING_DOMAIN_ZONE_H

#include "domain/common/Types.h"

namespace parking {

// CAM KẾT: capacity_ > 0; 0 <= occupied_ <= capacity_; 0 < nearFullThreshold_ < capacity_.
// nearFullThreshold_ = số chỗ TRỐNG còn lại thì coi là sắp đầy. Không setter.
// level(): Full nếu available()==0; NearFull nếu 0 < available() <= threshold; ngược lại Normal.
class Zone {
public:
    Zone(ZoneType type, int capacity, int nearFullThreshold);   // ném DomainError nếu sai
    Zone(const Zone&) = delete;
    Zone& operator=(const Zone&) = delete;

    ZoneType       type() const noexcept;
    int            capacity() const noexcept;
    int            occupied() const noexcept;
    int            available() const noexcept;
    int            nearFullThreshold() const noexcept;
    bool           hasSpace() const noexcept;
    OccupancyLevel level() const noexcept;

    void occupy();                                         // ném nếu đầy
    void release();                                        // ném nếu occupied_ == 0
    void changeCapacity(int newCapacity);                  // ném nếu < occupied_ hoặc <= threshold
    void changeThreshold(int newThreshold);                // ném nếu <= 0 hoặc >= capacity_
    void reconfigure(int newCapacity, int newThreshold);   // đổi đồng thời, kiểm tra cả hai

private:
    ZoneType type_;
    int      capacity_;
    int      occupied_;
    int      nearFullThreshold_;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_ZONE_H
