#ifndef PARKING_DOMAIN_I_CLOCK_H
#define PARKING_DOMAIN_I_CLOCK_H

#include "domain/value/DateTime.h"

namespace parking {

class IClock {
public:
    virtual ~IClock() = default;
    virtual DateTime now() const = 0;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_I_CLOCK_H
