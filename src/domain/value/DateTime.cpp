#include "domain/value/DateTime.h"
#include "domain/common/DomainError.h"

namespace parking {
namespace {

constexpr int kMinYear = 1970;
constexpr int kMaxYear = 9999;
constexpr std::int64_t kSecondsPerDay = 86400;

// Đổi Ngày dương lịch -> số ngày từ 1970-01-01 (thuật toán Howard Hinnant).
std::int64_t civilToDays(std::int64_t y, int m, int d) noexcept {
    y -= (m <= 2) ? 1 : 0;                                   // năm bắt đầu từ tháng 3
    const std::int64_t era = (y >= 0 ? y : y - 399) / 400;   // chu kỳ 400 năm
    const std::int64_t yoe = y - era * 400;                  // năm trong era [0, 399]
    const std::int64_t doy = (153 * (m > 2 ? m - 3 : m + 9) + 2) / 5 + d - 1;  // ngày trong năm [0, 365]
    const std::int64_t doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;            // ngày trong era
    return era * 146097 + doe - 719468;                      // 719468 = số ngày từ 0000-03-01 tới 1970-01-01
}

// Số ngày từ 1970-01-01 -> ngày dương lịch (chiều ngược lại).
void daysToCivil(std::int64_t z, std::int64_t& y, int& m, int& d) noexcept {
    z += 719468;
    const std::int64_t era = (z >= 0 ? z : z - 146096) / 146097;
    const std::int64_t doe = z - era * 146097;
    const std::int64_t yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
    const std::int64_t doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
    const std::int64_t mp = (5 * doy + 2) / 153;
    d = static_cast<int>(doy - (153 * mp + 2) / 5 + 1);
    m = static_cast<int>(mp < 10 ? mp + 3 : mp - 9);
    y = yoe + era * 400 + (m <= 2 ? 1 : 0);
}

}  // namespace

TimeOfDay::TimeOfDay(int hour, int minute, int second)
    : hour_(hour), minute_(minute), second_(second) {
    if (hour < 0 || hour > 23) throw DomainError("TimeOfDay: gio phai trong [0, 23]");
    if (minute < 0 || minute > 59) throw DomainError("TimeOfDay: phut phai trong [0, 59]");
    if (second < 0 || second > 59) throw DomainError("TimeOfDay: giay phai trong [0, 59]");
}

bool DateTime::isLeapYear(int y) noexcept {
    return (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
}

int DateTime::daysInMonth(int year, int month) {
    if (month < 1 || month > 12) throw DomainError("DateTime: thang phai trong [1, 12]");
    static constexpr int kDays[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
    if (month == 2 && isLeapYear(year)) return 29;
    return kDays[month - 1];
}

DateTime::DateTime(int year, int month, int day, int hour, int minute, int second)
    : year_(year), month_(month), day_(day), hour_(hour), minute_(minute), second_(second) {
    if (year < kMinYear || year > kMaxYear) throw DomainError("DateTime: nam phai trong [1970, 9999]");
    if (month < 1 || month > 12) throw DomainError("DateTime: thang phai trong [1, 12]");
    if (day < 1 || day > daysInMonth(year, month)) throw DomainError("DateTime: ngay khong hop le voi thang");
    (void)TimeOfDay(hour, minute, second);   // tái dùng kiểm tra giờ
}

DateTime::DateTime(std::int64_t epochSeconds)
    : year_(1970), month_(1), day_(1), hour_(0), minute_(0), second_(0) {
    std::int64_t days = epochSeconds / kSecondsPerDay;
    std::int64_t rem = epochSeconds % kSecondsPerDay;
    if (rem < 0) {
        rem += kSecondsPerDay;
        --days;
    }
    std::int64_t y = 0;
    int m = 0;
    int d = 0;
    daysToCivil(days, y, m, d);
    if (y < kMinYear || y > kMaxYear) throw DomainError("DateTime: epoch nam ngoai [1970, 9999]");
    year_ = static_cast<int>(y);
    month_ = m;
    day_ = d;
    hour_ = static_cast<int>(rem / 3600);
    minute_ = static_cast<int>((rem % 3600) / 60);
    second_ = static_cast<int>(rem % 60);
}

std::string DateTime::toString() const {
    auto pad = [](int v, std::size_t w) {
        std::string s = std::to_string(v);
        if (s.size() < w) s.insert(0, w - s.size(), '0');
        return s;
    };
    return pad(year_, 4) + "-" + pad(month_, 2) + "-" + pad(day_, 2) + " " + pad(hour_, 2) + ":" + pad(minute_, 2) +
           ":" + pad(second_, 2);
}

std::int64_t DateTime::daysSinceEpoch() const noexcept {
    return civilToDays(year_, month_, day_);
}

std::int64_t DateTime::secondsSinceEpoch() const noexcept {
    return daysSinceEpoch() * kSecondsPerDay + hour_ * 3600 + minute_ * 60 + second_;
}

DateTime DateTime::addDays(int days) const {
    std::int64_t y = 0;
    int m = 0;
    int d = 0;
    daysToCivil(daysSinceEpoch() + days, y, m, d);
    if (y < kMinYear || y > kMaxYear) throw DomainError("DateTime: addDays vuot khoi [1970, 9999]");
    return DateTime(static_cast<int>(y), m, d, hour_, minute_, second_);
}

DateTime DateTime::endOfDay() const {
    return DateTime(year_, month_, day_, 23, 59, 59);
}

}  // namespace parking