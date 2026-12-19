#ifndef PARKING_DOMAIN_ICLOCK_H
#define PARKING_DOMAIN_ICLOCK_H

#include "domain/value/DateTime.h"

namespace parking {

// Port: nguồn thời gian. Bản thật: infrastructure/SystemClock. Bản giả: tests/fakes/FakeClock.
class IClock {
public:
    virtual ~IClock() = default;
    virtual DateTime now() const = 0;
};

}  // namespace parking

#endif
