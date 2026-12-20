#ifndef PARKING_DOMAIN_DATETIMEEPOCH_H
#define PARKING_DOMAIN_DATETIMEEPOCH_H

#include <cstdint>

#include "domain/value/DateTime.h"

namespace parking {

// Cầu nối giữa hai bản DateTime đang tồn tại (khung của Phong: epochSeconds(); bản của Quý: secondsSinceEpoch()).
// Chỉ dùng phần chung của cả hai: constructor 6 số (năm, tháng, ngày, giờ, phút, giây) và các toán tử so sánh,
// nên mã của Pho biên dịch được với bản nào cũng được. Có thể xóa file này khi nhóm chốt một DateTime duy nhất.
namespace detail {
template <class T>
auto epochOf(const T& t, int) -> decltype(static_cast<std::int64_t>(t.epochSeconds())) {
    return t.epochSeconds();
}
template <class T>
auto epochOf(const T& t, long) -> decltype(static_cast<std::int64_t>(t.secondsSinceEpoch())) {
    return t.secondsSinceEpoch();
}
}  // namespace detail

inline std::int64_t epochOf(const DateTime& t) { return detail::epochOf(t, 0); }

// Giây kể từ 1970-01-01 00:00:00 (UTC) -> DateTime. Hợp lệ cho 1970..9999.
inline DateTime fromEpoch(std::int64_t s) {
    std::int64_t days = s / 86400;
    std::int64_t rem = s % 86400;
    if (rem < 0) {
        rem += 86400;
        --days;
    }
    const std::int64_t z = days + 719468;
    const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const std::int64_t doe = z - era * 146097;
    const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const std::int64_t mp = (5 * doy + 2) / 153;
    const int day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    const int month = static_cast<int>(mp + (mp < 10 ? 3 : -9));
    const int year = static_cast<int>(yoe + era * 400 + (month <= 2 ? 1 : 0));
    return DateTime(year, month, day, static_cast<int>(rem / 3600), static_cast<int>((rem % 3600) / 60),
                    static_cast<int>(rem % 60));
}

}  // namespace parking

#endif  // PARKING_DOMAIN_DATETIMEEPOCH_H
