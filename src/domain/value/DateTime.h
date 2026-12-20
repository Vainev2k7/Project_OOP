#ifndef PARKING_DOMAIN_DATETIME_H
#define PARKING_DOMAIN_DATETIME_H

#include <cstdint>
#include <stdexcept>
#include <string>

namespace parking
{
    class TimeOfDay
    {
        // CAM KẾT:
        // hour_ nằm trong khoảng [0, 23], minute_ và second_ nằm trong khoảng [0, 59], được kiểm tra ở constructor
        // Bất biến, so sánh theo giá trị (==, !=, <=, <)

    private:
        int hour_;
        int minute_;
        int second_;

    public:
        TimeOfDay(int hour, int minute, int second);
        // Tao cac getter
        int hour() const noexcept { return hour_; };
        int minute() const noexcept { return minute_; };
        int second() const noexcept { return second_; };
        int secondOfDay() const noexcept { return hour_ * 3600 + minute_ * 60 + second_; };

        // Khoi tao cac operator so sanh
        bool operator==(const TimeOfDay &o) const noexcept { return secondOfDay() == o.secondOfDay(); };
        bool operator!=(const TimeOfDay &o) const noexcept { return !(*this == o); };
        bool operator<(const TimeOfDay &o) const noexcept { return secondOfDay() < o.secondOfDay(); };
        bool operator<=(const TimeOfDay &o) const noexcept { return !(o < *this); };
    };
    class DateTime
    {
        // CAM KẾT:
        // Năm [1970, 9999], tháng [1, 12], ngày hợp lệ theo tháng và năm nhuận, giờ hợp lệ (qua TimeOfDay)
        // Bất biến: addDays/endOfDay trả DateTime mới và kiểm tra lại toàn bộ
        // Khong phụ thuộc <ctime>/<chrono>, giờ hiện tịa chỉ vào qua IClock
    private:
        int year_;
        int month_;
        int day_;
        int hour_;
        int minute_;
        int second_;

    public:
        DateTime(int year, int month, int day, int hour, int minute, int second);

        // --- Tương thích khung chung của Phong (giây kể từ 1970-01-01 UTC); mặc định = 1970-01-01 00:00:00 ---
        explicit DateTime(std::int64_t epochSeconds = 0);
        std::int64_t epochSeconds() const noexcept { return secondsSinceEpoch(); }
        std::string toString() const;  // "YYYY-MM-DD HH:MM:SS"

        // Tao getter:
        int year() const noexcept { return year_; }
        int month() const noexcept { return month_; }
        int day() const noexcept { return day_; }
        int hour() const noexcept { return hour_; }
        int minute() const noexcept { return minute_; }
        int second() const noexcept { return second_; }
        TimeOfDay timeOfDay() const { return TimeOfDay(hour_, minute_, second_); } // Trả về đối tượng TimeOfDay

        std::int64_t daysSinceEpoch() const noexcept;     // so ngay ke tu 1970-01-01
        std::int64_t secondsSinceEpoch() const noexcept; // so giay ke tu 1970-01-01

        DateTime addDays(int days) const;
        DateTime endOfDay() const;
        static bool isLeapYear(int year) noexcept;
        static int daysInMonth(int year, int month); // ném DomainError nếu tháng sai

        bool operator==(const DateTime &o) const noexcept { return secondsSinceEpoch() == o.secondsSinceEpoch(); }
        bool operator!=(const DateTime &o) const noexcept { return !(*this == o); }
        bool operator<(const DateTime &o) const noexcept { return secondsSinceEpoch() < o.secondsSinceEpoch(); }
        bool operator>(const DateTime &o) const noexcept { return o < *this; }
        bool operator<=(const DateTime &o) const noexcept { return !(o < *this); }
        bool operator>=(const DateTime &o) const noexcept { return !(*this < o); }
    };
} // namespace parking

#endif