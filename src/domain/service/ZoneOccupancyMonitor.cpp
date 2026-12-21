#include "domain/service/ZoneOccupancyMonitor.h"

#include "domain/value/OccupancyAlert.h"

namespace parking {

void ZoneOccupancyMonitor::observe(const Zone& zone, DateTime at) {
    OccupancyLevel& last = lastLevels_[static_cast<std::size_t>(zone.kind())];
    const OccupancyLevel now = zone.level();
    if (now == last) return;
    const OccupancyLevel prev = last;
    last = now;  // cập nhật trước: dù kênh lỗi cũng không báo lặp
    try {
        notifier_.notify(OccupancyAlert(zone.kind(), prev, now, zone.occupied(), zone.capacity(), at));
    } catch (...) {
        ++notifyFailures_;
    }
}

void ZoneOccupancyMonitor::syncFrom(const Zone& zone) {
    lastLevels_[static_cast<std::size_t>(zone.kind())] = zone.level();
}

}  // namespace parking
