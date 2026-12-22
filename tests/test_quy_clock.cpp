#include "domain/port/IClock.h"
#include "fakes/FakeClock.h"
#include "TestHarness.h"

using parking::DateTime;
using parking::IClock;
using parking::fake::FakeClock;

// Hàm domain giả định: chỉ biết IClock, không biết đồng hồ thật hay giả.
static DateTime readThroughPort(const IClock& clock) { return clock.now(); }

int test_quy_clock() {
    FakeClock clock;
    CHECK(clock.now() == DateTime(2026, 12, 16, 8, 0, 0));          // ngày cố định README Mục 6.4
    CHECK(readThroughPort(clock) == DateTime(2026, 12, 16, 8, 0, 0)); // gọi qua interface (đa hình)

    clock.set(DateTime(2026, 12, 16, 22, 0, 0));
    CHECK(readThroughPort(clock) == DateTime(2026, 12, 16, 22, 0, 0));
    clock.set(DateTime(2026, 12, 16, 22, 0, 1));
    CHECK(readThroughPort(clock) == DateTime(2026, 12, 16, 22, 0, 1));

    const FakeClock other(DateTime(2026, 12, 17, 6, 30, 0));
    CHECK(other.now() == DateTime(2026, 12, 17, 6, 30, 0));

    return testFailures() == 0 ? 0 : 1;
}