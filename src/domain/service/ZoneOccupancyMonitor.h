#ifndef PARKING_DOMAIN_ZONEOCCUPANCYMONITOR_H
#define PARKING_DOMAIN_ZONEOCCUPANCYMONITOR_H

#include <array>
#include <cstddef>

#include "domain/entity/Zone.h"
#include "domain/port/INotifier.h"
#include "domain/value/DateTime.h"

namespace parking {

// CAM KẾT: phát ĐÚNG MỘT OccupancyAlert mỗi lần mức lấp đầy của một phân khu đổi so với mức đã ghi nhận
// gần nhất; không báo lặp khi mức không đổi. Lỗi của INotifier bị bắt tại đây (đếm vào
// notifyFailures) và KHÔNG lan ra làm hỏng luồng xe vào/ra; mức vẫn được cập nhật.
// Giữ INotifier& không sở hữu (phải sống lâu hơn monitor); chỉ mượn const Zone& trong lời gọi.
class ZoneOccupancyMonitor {
public:
    explicit ZoneOccupancyMonitor(INotifier& notifier) : notifier_(notifier) {}

    void observe(const Zone& zone, DateTime at);
    // Đồng bộ mức hiện tại mà KHÔNG thông báo (dùng sau khi nạp snapshot, tránh báo giả).
    void syncFrom(const Zone& zone);

    OccupancyLevel lastLevel(ZoneKind kind) const { return lastLevels_[static_cast<std::size_t>(kind)]; }
    int notifyFailures() const { return notifyFailures_; }

private:
    INotifier& notifier_;
    std::array<OccupancyLevel, kZoneCount> lastLevels_{OccupancyLevel::Normal, OccupancyLevel::Normal,
                                                       OccupancyLevel::Normal};
    int notifyFailures_ = 0;
};

}  // namespace parking

#endif
