#ifndef PARKING_DOMAIN_MONEY_H
#define PARKING_DOMAIN_MONEY_H

#include <limits>
#include <stdexcept>

namespace parking {

class Money {
public:
    explicit Money(long long vnd) : vnd_(vnd) {
        if (vnd_ < 0) {
            throw std::invalid_argument("Money: so tien khong duoc am");
        }
    }

    long long vnd() const { return vnd_; }

    Money operator+(const Money& other) const {
        if (vnd_ > std::numeric_limits<long long>::max() - other.vnd_) {
            throw std::overflow_error("Money: tran so khi cong");
        }
        return Money{vnd_ + other.vnd_};
    }

    bool operator==(const Money& other) const { return vnd_ == other.vnd_; }
    bool operator!=(const Money& other) const { return vnd_ != other.vnd_; }
    bool operator<(const Money& other) const { return vnd_ < other.vnd_; }
    bool operator<=(const Money& other) const { return vnd_ <= other.vnd_; }

private:
    long long vnd_;
};

} 

#endif
