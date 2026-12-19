#ifndef PARKING_INFRA_SYSTEMCLOCK_H
#define PARKING_INFRA_SYSTEMCLOCK_H

#include "domain/port/IClock.h"

namespace parking::infra {

// Bản thật của IClock (đọc đồng hồ hệ thống). Domain KHÔNG được include <chrono>.
class SystemClock final : public IClock {
public:
    DateTime now() const override;
};

}  // namespace parking::infra

#endif
