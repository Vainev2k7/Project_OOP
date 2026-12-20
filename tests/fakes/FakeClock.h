#ifndef PARKING_FAKE_FAKECLOCK_H
#define PARKING_FAKE_FAKECLOCK_H

#include "domain/port/IClock.h"
#include "domain/value/DateTime.h"

namespace parking::fake {

// Đồng hồ giả: test đặt đúng thời điểm cần (ví dụ 22:00:00 / 22:00:01). Mặc định ngày cố định README Mục 6.4.
class FakeClock final : public IClock {
public:
    FakeClock() = default;
    explicit FakeClock(const DateTime& start) : now_(start) {}

    DateTime now() const override { return now_; }
    void set(const DateTime& t) { now_ = t; }
    // Tương thích test của Phong/Pho (khung chung).
    void setNow(const DateTime& t) { now_ = t; }
    void advanceSeconds(long long s) { now_ = DateTime(now_.epochSeconds() + s); }

private:
    DateTime now_{2026, 12, 16, 8, 0, 0};
};

}  // namespace parking::fake

#endif  // PARKING_FAKE_FAKECLOCK_H