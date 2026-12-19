#ifndef PARKING_DOMAIN_DATETIME_H
#define PARKING_DOMAIN_DATETIME_H

#include <cstdint>

namespace parking {

// TẠM THỜI (placeholder) để khung biên dịch được.
// Quý thay bằng DateTime đầy đủ (lịch dương, 1970..9999, addDays...) giữ nguyên tên class.
// CAM KẾT: bất biến; so sánh theo giá trị.
class DateTime {
public:
    explicit DateTime(std::int64_t epochSeconds = 0) : seconds_(epochSeconds) {}
    std::int64_t epochSeconds() const { return seconds_; }
    bool operator==(const DateTime& o) const { return seconds_ == o.seconds_; }
    bool operator!=(const DateTime& o) const { return !(*this == o); }
    bool operator<(const DateTime& o) const { return seconds_ < o.seconds_; }

private:
    std::int64_t seconds_;
};

}  // namespace parking

#endif
