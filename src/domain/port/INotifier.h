#ifndef PARKING_DOMAIN_I_NOTIFIER_H
#define PARKING_DOMAIN_I_NOTIFIER_H

#include "domain/value/OccupancyAlert.h"

namespace parking {

// Hợp đồng: có thể ném lỗi bất kỳ; nơi gọi (ZoneOccupancyMonitor) phải tự bắt.
class INotifier {
public:
    virtual ~INotifier() = default;
    virtual void notify(const OccupancyAlert& alert) = 0;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_I_NOTIFIER_H
