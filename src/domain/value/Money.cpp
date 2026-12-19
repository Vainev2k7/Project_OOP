#include "domain/value/Money.h"
#include "domain/common/DomainError.h"
#include <limits>

namespace parking
{
    namespace
    {
        // Bien kMax chiu trach nhiem dung de kiem tra tran so dam bao cam ket Money
        constexpr std::int64_t kMax = std::numeric_limits<std::int64_t>::max(); // Hang noi bo: kPascalCase
    }
    Money::Money(std::int64_t vnd)
        : vnd_(vnd)
    {
        if (vnd < 0)
            throw DomainError("Money: So tien am");
    }
    Money Money::operator+(const Money &other) const
    {
        if (vnd_ > kMax - other.vnd_)
            throw DomainError("Money: tran so khi cong");
        return Money(vnd_ + other.vnd_);
    }
    // Times dung de cong don phi phat qua dem overnightFee().times(nights).
    Money Money::times(int factor) const
    {
        if (factor < 0)
            throw DomainError("Money: he so nhan am");
        if (factor > 0 && vnd_ > kMax / factor)
            throw DomainError("Money: tran so khi nhan");
        return Money(vnd_ * factor);
    }
    Money Money::subFloorZero(const Money &other) const noexcept
    {
        if (vnd_ <= other.vnd_)
        {
            return Money(0);
        }
        return Money(vnd_ - other.vnd_);
    }
    Money Money::checkedSub(const Money &other) const
    {
        if (vnd_ < other.vnd_) throw DomainError("Money: ket qua tru am");
        return Money(vnd_ - other.vnd_);
    }
}