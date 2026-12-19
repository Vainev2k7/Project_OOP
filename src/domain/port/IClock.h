#ifndef PARKING_DOMAIN_ICLOCK_H
#define PARKING_DOMAIN_ICLOCK_H

#include "domain/value/DateTime.h"

namespace parking {

// Cổng (port) lấy giờ hiện tại. Domain chỉ biết interface này; giờ thật nằm ở infra (SystemClock),
// giờ giả cho test nằm ở tests/fakes (FakeClock).
class IClock {
public:
    virtual ~IClock() = default;
    virtual DateTime now() const = 0;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_ICLOCK_H