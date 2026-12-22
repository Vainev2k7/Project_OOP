#ifndef PARKING_DOMAIN_ZONE_H
#define PARKING_DOMAIN_ZONE_H

#include <cstddef>
#include <string>

#include "domain/common/Types.h"

namespace parking {

// Phân khu đỗ xe: mỗi loại xe đúng một phân khu, dùng lại ZoneType trong Types.h (khung chung), không tự tạo enum riêng.
using ZoneKind = ZoneType;
constexpr std::size_t kZoneCount = 3;

enum class OccupancyLevel { Normal, NearFull, Full };

std::string zoneName(ZoneKind kind);
std::string levelName(OccupancyLevel level);

// CAM KẾT (Entity, cấm copy):
//   capacity > 0; 0 <= occupied <= capacity; 0 < nearFullThreshold < capacity.
//   Thiết lập ở constructor; không có setter. Mọi thao tác hoặc giữ nguyên cam kết
//   hoặc ném DomainError và KHÔNG đổi trạng thái (strong guarantee).
// nearFullThreshold = số chỗ trống còn lại tối đa để coi là "Sắp đầy".
class Zone {
public:
    Zone(ZoneKind kind, int capacity, int nearFullThreshold, int occupied = 0);
    Zone(const Zone&) = delete;
    Zone& operator=(const Zone&) = delete;

    ZoneKind kind() const { return kind_; }
    int capacity() const { return capacity_; }
    int occupied() const { return occupied_; }
    int nearFullThreshold() const { return nearFullThreshold_; }
    int available() const { return capacity_ - occupied_; }

    // Full: hết chỗ; NearFull: còn <= ngưỡng chỗ trống; ngược lại Normal.
    OccupancyLevel level() const;

    void occupy();    // ném nếu đã đầy
    void release();   // ném nếu không có xe nào
    void changeCapacity(int newCapacity);    // ném nếu < occupied hoặc <= ngưỡng
    void changeThreshold(int newThreshold);  // ném nếu <= 0 hoặc >= capacity
    void reconfigure(int newCapacity, int newThreshold);  // đổi đồng thời, kiểm tra cả hai
    // Khôi phục từ bản chụp: kiểm tra đủ cả ba giá trị theo cam kết rồi mới gán (ném thì không đổi gì).
    void restoreState(int capacity, int nearFullThreshold, int occupied);

private:
    ZoneKind kind_;
    int capacity_;
    int nearFullThreshold_;
    int occupied_;
};

}  // namespace parking

#endif
