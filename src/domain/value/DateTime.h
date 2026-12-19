#ifndef PARKING_DOMAIN_DATETIME_H
#define PARKING_DOMAIN_DATETIME_H

#include <cstdint>
#include <stdexcept>
#include <string>

namespace parking {

// TẠM THỜI (placeholder) để khung biên dịch được.
// Quý thay bằng DateTime đầy đủ (lịch dương, 1970..9999, addDays...) giữ nguyên tên class và các hàm đang dùng.
// CAM KẾT: bất biến; so sánh theo giá trị (theo số giây kể từ epoch, UTC, không múi giờ).
class DateTime {
public:
    explicit DateTime(std::int64_t epochSeconds = 0) : seconds_(epochSeconds) {}

    // Dựng từ ngày giờ lịch (dùng trong báo cáo ca và test của YC3).
    DateTime(int year, int month, int day, int hour, int minute, int second)
        : seconds_(fromCivil(year, month, day, hour, minute, second)) {}

    std::int64_t epochSeconds() const { return seconds_; }

    // "YYYY-MM-DD HH:MM:SS"
    std::string toString() const {
        std::int64_t days = seconds_ / 86400;
        std::int64_t rem = seconds_ % 86400;
        if (rem < 0) { rem += 86400; --days; }
        // Chuyển số ngày kể từ 1970-01-01 sang ngày lịch (thuật toán Howard Hinnant).
        const std::int64_t z = days + 719468;
        const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
        const std::int64_t doe = z - era * 146097;
        const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        const std::int64_t mp = (5 * doy + 2) / 153;
        const int d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
        const int m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
        const int y = static_cast<int>(yoe + era * 400 + (m <= 2 ? 1 : 0));
        return pad(y, 4) + "-" + pad(m, 2) + "-" + pad(d, 2) + " " +
               pad(static_cast<int>(rem / 3600), 2) + ":" +
               pad(static_cast<int>(rem % 3600 / 60), 2) + ":" +
               pad(static_cast<int>(rem % 60), 2);
    }

    bool operator==(const DateTime& o) const { return seconds_ == o.seconds_; }
    bool operator!=(const DateTime& o) const { return seconds_ != o.seconds_; }
    bool operator<(const DateTime& o) const { return seconds_ < o.seconds_; }
    bool operator<=(const DateTime& o) const { return seconds_ <= o.seconds_; }
    bool operator>(const DateTime& o) const { return seconds_ > o.seconds_; }
    bool operator>=(const DateTime& o) const { return seconds_ >= o.seconds_; }

private:
    static std::string pad(int v, int width) {
        std::string s = std::to_string(v);
        while (static_cast<int>(s.size()) < width) s.insert(s.begin(), '0');
        return s;
    }

    static std::int64_t fromCivil(int y, int m, int d, int hh, int mm, int ss) {
        if (m < 1 || m > 12 || d < 1 || d > 31 || hh < 0 || hh > 23 ||
            mm < 0 || mm > 59 || ss < 0 || ss > 59) {
            throw std::invalid_argument("DateTime: giá trị ngày giờ không hợp lệ");
        }
        y -= m <= 2;
        const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
        const std::int64_t yoe = y - era * 400;
        const std::int64_t doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
        const std::int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        const std::int64_t days = era * 146097 + doe - 719468;
        return days * 86400 + hh * 3600 + mm * 60 + ss;
    }

    std::int64_t seconds_;
};

}  // namespace parking

#endif
