#ifndef PARKING_DOMAIN_MONTHLY_PASS_H
#define PARKING_DOMAIN_MONTHLY_PASS_H

#include <string>
#include "domain/common/LifetimeTrace.h"
#include "domain/common/Types.h"
#include "domain/value/DateTime.h"
#include "domain/value/LicensePlate.h"

namespace parking {

// CAM KẾT: code_ không rỗng, không đổi; plate_ không đổi; validFrom_ là 00:00:00,
// validTo_ là 23:59:59 và validTo_ >= validFrom_; Locked là trạng thái cuối. Không copy.
// Chỉ dùng cho xe máy (registry chỉ nhận đăng ký xe máy).
class MonthlyPass {
public:
    MonthlyPass(std::string code, LicensePlate plate, const DateTime& startDay);
                // validFrom = startDay 00:00:00, validTo = startDay + 29 ngày, 23:59:59
    MonthlyPass(std::string code, LicensePlate plate, const DateTime& validFrom,
                const DateTime& validTo);          // (bổ sung) cấp lại khi mất / nạp lại
    MonthlyPass(const MonthlyPass&) = delete;
    MonthlyPass& operator=(const MonthlyPass&) = delete;

    const std::string&  code() const noexcept;
    const LicensePlate& plate() const noexcept;
    DateTime            validFrom() const;
    DateTime            validTo() const;
    PassStatus          status() const noexcept;
    bool                isLocked() const noexcept;

    bool covers(const DateTime& t) const noexcept;                         // !locked, validFrom <= t <= validTo
    bool admits(const LicensePlate& p, const DateTime& t) const noexcept;  // covers(t) && plate_ == p
    void renew(const DateTime& today);       // quy tắc D3 1.3 điểm 2; ném nếu Locked
    void lock();                             // ném nếu đã Locked

private:
    std::string  code_;
    LicensePlate plate_;
    DateTime     validFrom_, validTo_;
    PassStatus   status_;
    LifetimeTag  tag_;                       // (nếu chốt QĐ8) – luôn là thành viên cuối
};

}  // namespace parking

#endif  // PARKING_DOMAIN_MONTHLY_PASS_H
