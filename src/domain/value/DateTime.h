#ifndef PARKING_DOMAIN_DATETIME_H
#define PARKING_DOMAIN_DATETIME_H

#include "domain/common/DomainError.h"

#include <cstddef>
#include <cstdint>
#include <string>

namespace parking {

// TẠM THỜI (placeholder mở rộng tương thích giữa main và YC3/MC2).
// Quý thay bằng DateTime đầy đủ (lịch dương, 1970..9999, addDays...) giữ nguyên tên class.
// CAM KẾT: bất biến; so sánh theo giá trị; không phụ thuộc thư viện I/O hay <ctime>/<chrono>.
class DateTime {
public:
    explicit DateTime(std::int64_t epochSeconds = 0) : seconds_(epochSeconds) {}

    DateTime(int year, int month, int day, int hour, int minute, int second) {
        if (year < 1970 || year > 9999 || month < 1 || month > 12 ||
            day < 1 || day > daysInMonth(year, month) ||
            hour < 0 || hour > 23 || minute < 0 || minute > 59 ||
            second < 0 || second > 59) {
            throw DomainError("DateTime: giá trị ngày giờ không hợp lệ");
        }
        const std::int64_t days = daysFromCivil(year, month, day);
        seconds_ = days * 86400 +
                   static_cast<std::int64_t>(hour) * 3600 +
                   static_cast<std::int64_t>(minute) * 60 +
                   static_cast<std::int64_t>(second);
    }

    std::int64_t epochSeconds() const { return seconds_; }

    std::string toString() const {
        std::int64_t days = seconds_ / 86400;
        std::int64_t rem = seconds_ % 86400;
        if (rem < 0) {
            rem += 86400;
            --days;
        }
        int year = 0;
        int month = 0;
        int day = 0;
        civilFromDays(days, year, month, day);
        const int hour = static_cast<int>(rem / 3600);
        const int minute = static_cast<int>((rem % 3600) / 60);
        const int second = static_cast<int>(rem % 60);
        return pad(year, 4) + "-" + pad(month, 2) + "-" + pad(day, 2) + " " +
               pad(hour, 2) + ":" + pad(minute, 2) + ":" + pad(second, 2);
    }

    bool operator==(const DateTime& o) const { return seconds_ == o.seconds_; }
    bool operator!=(const DateTime& o) const { return seconds_ != o.seconds_; }
    bool operator<(const DateTime& o) const { return seconds_ < o.seconds_; }
    bool operator<=(const DateTime& o) const { return seconds_ <= o.seconds_; }
    bool operator>(const DateTime& o) const { return seconds_ > o.seconds_; }
    bool operator>=(const DateTime& o) const { return seconds_ >= o.seconds_; }

private:
    static bool isLeapYear(int year) {
        return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
    }

    static int daysInMonth(int year, int month) {
        static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
        if (month == 2 && isLeapYear(year)) {
            return 29;
        }
        return kDays[month - 1];
    }

    static std::int64_t daysFromCivil(int y, int m, int d) {
        y -= (m <= 2) ? 1 : 0;
        const std::int64_t era = (y >= 0 ? y : y - 399) / 400;
        const std::int64_t yoe = static_cast<std::int64_t>(y) - era * 400;
        const std::int64_t doy =
            (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + static_cast<std::int64_t>(d) - 1;
        const std::int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
        return era * 146097 + doe - 719468;
    }

    static void civilFromDays(std::int64_t z, int& year, int& month, int& day) {
        z += 719468;
        const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
        const std::int64_t doe = z - era * 146097;
        const std::int64_t yoe =
            (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
        const std::int64_t y = yoe + era * 400;
        const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
        const std::int64_t mp = (5 * doy + 2) / 153;
        day = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
        month = static_cast<int>(mp + (mp < 10 ? 3 : -9));
        year = static_cast<int>(y + (month <= 2 ? 1 : 0));
    }

    static std::string pad(int value, std::size_t width) {
        std::string s = std::to_string(value);
        if (s.size() < width) {
            s.insert(0, width - s.size(), '0');
        }
        return s;
    }

    std::int64_t seconds_ = 0;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_DATETIME_H
