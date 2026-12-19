// src/infra/SystemClock.h
#ifndef PARKING_INFRA_SYSTEMCLOCK_H
#define PARKING_INFRA_SYSTEMCLOCK_H

#include "domain/port/IClock.h"

namespace parking::infra {

// Đồng hồ thật: đọc giờ máy (giờ địa phương). Chỉ main.cpp tạo đối tượng này.
class SystemClock final : public IClock {
public:
    DateTime now() const override;
};

}  // namespace parking::infra

#endif  // PARKING_INFRA_SYSTEMCLOCK_H