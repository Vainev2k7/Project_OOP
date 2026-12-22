#include "domain/value/DateTime.h"
#include "domain/common/DomainError.h"
#include "TestHarness.h"

#include <limits>

using parking::DateTime;
using parking::DomainError;
using parking::TimeOfDay;

int test_quy_datetime() {
    // ===== TimeOfDay =====
    CHECK_NOTHROW(TimeOfDay(0, 0, 0));
    CHECK_NOTHROW(TimeOfDay(23, 59, 59));
    CHECK_EQ(TimeOfDay(22, 0, 0).secondOfDay(), 79200);
    CHECK(TimeOfDay(22, 0, 0) < TimeOfDay(22, 0, 1));
    CHECK(TimeOfDay(22, 0, 0) <= TimeOfDay(22, 0, 0));
    CHECK(TimeOfDay(22, 0, 0) != TimeOfDay(22, 0, 1));
    CHECK_THROWS(TimeOfDay(24, 0, 0), DomainError);
    CHECK_THROWS(TimeOfDay(-1, 0, 0), DomainError);
    CHECK_THROWS(TimeOfDay(0, 60, 0), DomainError);
    CHECK_THROWS(TimeOfDay(0, 0, 60), DomainError);

    // ===== DateTime: miền giá trị =====
    CHECK_NOTHROW(DateTime(1970, 1, 1, 0, 0, 0));
    CHECK_NOTHROW(DateTime(9999, 12, 31, 23, 59, 59));
    CHECK_EQ(DateTime(1970, 1, 1, 0, 0, 0).daysSinceEpoch(), 0);
    CHECK_EQ(DateTime(1970, 1, 1, 0, 0, 0).secondsSinceEpoch(), 0);
    CHECK_EQ(DateTime(1970, 1, 2, 0, 0, 1).secondsSinceEpoch(), 86401);
    CHECK_THROWS(DateTime(1969, 12, 31, 23, 59, 59), DomainError);
    CHECK_THROWS(DateTime(10000, 1, 1, 0, 0, 0), DomainError);
    CHECK_THROWS(DateTime(2026, 0, 1, 0, 0, 0), DomainError);
    CHECK_THROWS(DateTime(2026, 13, 1, 0, 0, 0), DomainError);
    CHECK_THROWS(DateTime(2026, 1, 0, 0, 0, 0), DomainError);
    CHECK_THROWS(DateTime(2026, 1, 32, 0, 0, 0), DomainError);
    CHECK_THROWS(DateTime(2026, 4, 31, 0, 0, 0), DomainError);
    CHECK_THROWS(DateTime(2026, 12, 16, 24, 0, 0), DomainError);   // lỗi giờ đi qua TimeOfDay

    // ===== Năm nhuận =====
    CHECK(DateTime::isLeapYear(2024));
    CHECK(DateTime::isLeapYear(2000));
    CHECK(!DateTime::isLeapYear(2100));
    CHECK(!DateTime::isLeapYear(2026));
    CHECK_EQ(DateTime::daysInMonth(2000, 2), 29);
    CHECK_EQ(DateTime::daysInMonth(2100, 2), 28);
    CHECK_THROWS(DateTime::daysInMonth(2026, 13), DomainError);
    CHECK_NOTHROW(DateTime(2024, 2, 29, 0, 0, 0));
    CHECK_NOTHROW(DateTime(2000, 2, 29, 0, 0, 0));
    CHECK_THROWS(DateTime(2100, 2, 29, 0, 0, 0), DomainError);
    CHECK_THROWS(DateTime(2026, 2, 29, 0, 0, 0), DomainError);

    // ===== addDays =====
    CHECK_EQ(DateTime(2024, 2, 1, 8, 0, 0).addDays(30), DateTime(2024, 3, 2, 8, 0, 0));      // năm nhuận
    CHECK_EQ(DateTime(2026, 2, 1, 8, 0, 0).addDays(30), DateTime(2026, 3, 3, 8, 0, 0));      // năm thường
    CHECK_EQ(DateTime(2026, 12, 31, 21, 55, 0).addDays(1), DateTime(2027, 1, 1, 21, 55, 0)); // qua giao thừa
    CHECK_EQ(DateTime(2024, 3, 1, 0, 0, 0).addDays(-1), DateTime(2024, 2, 29, 0, 0, 0));     // lùi về 29/02
    CHECK_EQ(DateTime(2026, 12, 16, 8, 0, 0).addDays(0), DateTime(2026, 12, 16, 8, 0, 0));
    CHECK_THROWS(DateTime(9999, 12, 31, 0, 0, 0).addDays(1), DomainError);
    CHECK_THROWS(DateTime(1970, 1, 1, 0, 0, 0).addDays(-1), DomainError);
    CHECK_THROWS(DateTime(1970, 1, 1, 0, 0, 0).addDays(std::numeric_limits<int>::max()), DomainError);

    // ===== endOfDay, timeOfDay =====
    CHECK_EQ(DateTime(2026, 12, 16, 8, 0, 0).endOfDay(), DateTime(2026, 12, 16, 23, 59, 59));
    CHECK_EQ(DateTime(2026, 12, 16, 22, 0, 0).timeOfDay(), TimeOfDay(22, 0, 0));

    // ===== So sánh tới từng giây (nền cho mốc đóng cổng ở bước 4) =====
    const DateTime closeAt(2026, 12, 16, 22, 0, 0);
    const DateTime oneSecLater(2026, 12, 16, 22, 0, 1);
    CHECK(closeAt < oneSecLater);
    CHECK(oneSecLater > closeAt);
    CHECK(closeAt <= closeAt);
    CHECK(closeAt >= closeAt);
    CHECK(closeAt != oneSecLater);
    CHECK(!(closeAt != DateTime(2026, 12, 16, 22, 0, 0)));

    return testFailures() == 0 ? 0 : 1;
}