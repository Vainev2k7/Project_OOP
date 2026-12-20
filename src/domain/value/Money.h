#ifndef PARKING_DOMAIN_VALUE_MONEY_H
#define PARKING_DOMAIN_VALUE_MONEY_H

#include "domain/common/DomainError.h"

#include <limits>

namespace parking {

// TẠM THỜI (placeholder) để khung domain_core biên dịch độc lập không phụ thuộc tests/.
// Quý thay bằng Money đầy đủ khi merge nhánh cá nhân (giữ nguyên tên class và bất biến >= 0).
// CAM KẾT: Value Object bất biến (Rule of Zero); vnd_ >= 0; cộng chống tràn số.
class Money {
public:
    explicit Money(long long vnd = 0) : vnd_(vnd) {
        if (vnd_ < 0) {
            throw DomainError("Money: số tiền không được âm");
        }
    }

    long long vnd() const { return vnd_; }

    Money operator+(const Money& other) const {
        if (vnd_ > std::numeric_limits<long long>::max() - other.vnd_) {
            throw DomainError("Money: tràn số khi cộng");
        }
        return Money{vnd_ + other.vnd_};
    }

    bool operator==(const Money& other) const { return vnd_ == other.vnd_; }
    bool operator!=(const Money& other) const { return vnd_ != other.vnd_; }
    bool operator<(const Money& other) const { return vnd_ < other.vnd_; }
    bool operator<=(const Money& other) const { return vnd_ <= other.vnd_; }
    bool operator>(const Money& other) const { return vnd_ > other.vnd_; }
    bool operator>=(const Money& other) const { return vnd_ >= other.vnd_; }

private:
    long long vnd_;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_VALUE_MONEY_H
