#ifndef PARKING_FAKE_FAKECLOCK_H
#define PARKING_FAKE_FAKECLOCK_H

#include "domain/port/IClock.h"

namespace parking::fake {

// Đồng hồ giả cho test: tự đặt giờ, tự tua. Dùng để test mốc 22:00, hết hạn thẻ...
class FakeClock final : public IClock {
public:
    explicit FakeClock(DateTime start = DateTime(0)) : now_(start) {}
    DateTime now() const override { return now_; }
    void setNow(DateTime t) { now_ = t; }
    void advanceSeconds(long long s) { now_ = DateTime(now_.epochSeconds() + s); }

private:
    DateTime now_;
};

}  // namespace parking::fake

#endif
