#include "domain/service/ZoneOccupancyMonitor.h"

#include <cstddef>
#include <optional>

namespace parking {

ZoneOccupancyMonitor::ZoneOccupancyMonitor(INotifier& notifier)
    : notifier_(notifier),
      lastLevels_{OccupancyLevel::Normal, OccupancyLevel::Normal, OccupancyLevel::Normal},
      nearFullArmed_{true, true, true} {}

void ZoneOccupancyMonitor::syncFromZones(const std::array<Zone, 3>& zones) {
    for (const Zone& zone : zones) {
        const std::size_t i = zoneIndex(zone.type());
        lastLevels_[i] = zone.level();
        // Chỉ khi đang ở mức Normal mới được phép báo "sắp đầy" lần tới.
        nearFullArmed_[i] = (zone.level() == OccupancyLevel::Normal);
    }
}

void ZoneOccupancyMonitor::observe(const Zone& zone, const DateTime& at) noexcept {
    try {
        const std::size_t i = zoneIndex(zone.type());
        const OccupancyLevel previous = lastLevels_[i];
        const OccupancyLevel current = zone.level();

        // Quy tắc QĐ3: quyết định báo hay không, rồi cập nhật trạng thái trước khi gọi notifier
        // để lỗi của notifier không làm lệch lastLevels_.
        bool shouldAlert = false;
        if (current == OccupancyLevel::Full) {
            shouldAlert = previous != OccupancyLevel::Full;                    // (a)
        } else if (previous == OccupancyLevel::Full) {
            shouldAlert = true;                                                // (b)
            nearFullArmed_[i] = (current == OccupancyLevel::Normal);
        } else if (current == OccupancyLevel::NearFull) {
            if (nearFullArmed_[i]) {                                           // (c)
                shouldAlert = true;
                nearFullArmed_[i] = false;
            }
        } else {
            nearFullArmed_[i] = true;                                          // (d)
        }
        lastLevels_[i] = current;

        if (!shouldAlert) return;
        const OccupancyAlert alert(zone.type(), previous, current, zone.occupied(),
                                   zone.capacity(), at);
        try {
            notifier_.notify(alert);
        } catch (...) {
            ++failedCount_;   // cô lập lỗi: nghiệp vụ gọi observe không bị ảnh hưởng
        }
    } catch (...) {
        ++failedCount_;
    }
}

OccupancyLevel ZoneOccupancyMonitor::lastLevel(ZoneType zone) const noexcept {
    return lastLevels_[zoneIndex(zone)];
}

int ZoneOccupancyMonitor::failedNotifications() const noexcept { return failedCount_; }

}  // namespace parking
