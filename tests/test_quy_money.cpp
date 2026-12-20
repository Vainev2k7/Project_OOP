#include "domain/value/Money.h"
#include "domain/common/DomainError.h"
#include "TestHarness.h"
#include <limits> // thêm ở đầu file, sau các include hiện có

using parking::DomainError;
using parking::Money;

int test_quy_money()
{

    const auto kMax = std::numeric_limits<std::int64_t>::max();

    // --- Hợp lệ ---
    CHECK_NOTHROW(Money{0});
    CHECK_EQ((Money(4000) + Money(50000)).vnd(), 54000);
    CHECK_EQ(Money(50000).times(3).vnd(), 150000);
    CHECK_EQ(Money(10000).checkedSub(Money(4000)).vnd(), 6000);
    CHECK(Money(4000) == Money(4000));
    CHECK(Money(4000) != Money(5000));
    CHECK(!(Money(4000) != Money(4000)));

    // --- Biên ---
    CHECK_EQ(Money(4000).checkedSub(Money(4000)).vnd(), 0);    // trừ bằng nhau ra 0
    CHECK_EQ(Money(3000).subFloorZero(Money(10000)).vnd(), 0); // chạm sàn 0
    CHECK_EQ(Money(50000).times(0).vnd(), 0);
    CHECK_EQ((Money(kMax - 1) + Money(1)).vnd(), kMax); // vừa chạm MAX

    // --- Cố tình vi phạm ---
    CHECK_THROWS(Money{-1}, DomainError);
    CHECK_THROWS(Money(3000).checkedSub(Money(10000)), DomainError);
    CHECK_THROWS(Money(4000).times(-1), DomainError);
    CHECK_THROWS(Money(kMax) + Money(1), DomainError);
    CHECK_THROWS(Money(kMax / 2 + 1).times(2), DomainError);

    return testFailures() == 0 ? 0 : 1;
}