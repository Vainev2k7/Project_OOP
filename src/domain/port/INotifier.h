#ifndef PARKING_DOMAIN_INOTIFIER_H
#define PARKING_DOMAIN_INOTIFIER_H

#include "domain/value/OccupancyAlert.h"

namespace parking {

// Port: kênh thông báo mức lấp đầy phân khu (YC4 - Pho).
// Bản thật: infrastructure/ConsoleNotifier. Bản giả: tests/fakes (RecordingNotifier, FailingNotifier).
// Cài đặt được phép ném lỗi; ZoneOccupancyMonitor chịu trách nhiệm cô lập lỗi đó.
class INotifier {
public:
    virtual ~INotifier() = default;
    virtual void notify(const OccupancyAlert& alert) = 0;
};

}  // namespace parking

#endif
