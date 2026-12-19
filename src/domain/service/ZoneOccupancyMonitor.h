#ifndef PARKING_DOMAIN_ZONE_OCCUPANCY_MONITOR_H
#define PARKING_DOMAIN_ZONE_OCCUPANCY_MONITOR_H

#include <array>
#include "domain/entity/Zone.h"
#include "domain/port/INotifier.h"

namespace parking {

// CAM KẾT: lastLevels_ phản ánh mức gần nhất của từng khu; mỗi lần đổi mức (theo quy tắc QĐ3)
// phát đúng 1 OccupancyAlert; về 0 chỉ báo Full; lỗi của INotifier bị bắt bên trong, không
// lan ra, vẫn cập nhật lastLevels_; syncFromZones() đồng bộ khi nạp lại để không báo giả.
class ZoneOccupancyMonitor {
public:
    explicit ZoneOccupancyMonitor(INotifier& notifier);
    ZoneOccupancyMonitor(const ZoneOccupancyMonitor&) = delete;
    ZoneOccupancyMonitor& operator=(const ZoneOccupancyMonitor&) = delete;

    void           syncFromZones(const std::array<Zone, 3>& zones);
    void           observe(const Zone& zone, const DateTime& at) noexcept;
    OccupancyLevel lastLevel(ZoneType zone) const noexcept;
    int            failedNotifications() const noexcept;

private:
    INotifier&                    notifier_;      // không sở hữu; main() sống lâu hơn
    std::array<OccupancyLevel, 3> lastLevels_;
    std::array<bool, 3>           nearFullArmed_; // (bổ sung) chống báo lặp quanh ngưỡng (D2 YC4)
    int                           failedCount_ = 0;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_ZONE_OCCUPANCY_MONITOR_H
