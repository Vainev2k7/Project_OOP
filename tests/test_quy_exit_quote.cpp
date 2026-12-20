#include "domain/value/ExitQuote.h"
#include "domain/common/DomainError.h"
#include "TestHarness.h"

#include <cstdint>
#include <limits>

using parking::DateTime;
using parking::DomainError;
using parking::ExitCharges;
using parking::ExitKind;
using parking::ExitQuote;
using parking::Money;

// Dựng ExitCharges ngắn gọn cho test (tránh dấu phẩy trong macro).
static ExitCharges charges(std::int64_t base, int nights, std::int64_t overnight, std::int64_t penalty) {
    ExitCharges c;
    c.baseFee = Money(base);
    c.nights = nights;
    c.overnightFee = Money(overnight);
    c.penalty = Money(penalty);
    return c;
}

int test_quy_exit_quote() {
    const DateTime t0(2026, 12, 16, 21, 59, 0);
    const DateTime t1(2026, 12, 16, 21, 59, 30);

    // ===== Hợp lệ =====
    const ExitQuote normal(1, ExitKind::Normal, t0, charges(4000, 0, 0, 0));
    CHECK_EQ(normal.total().vnd(), 4000);
    const ExitQuote overnight(1, ExitKind::Normal, t0, charges(4000, 2, 100000, 0));
    CHECK_EQ(overnight.total().vnd(), 104000);
    CHECK_EQ(overnight.nights(), 2);
    const ExitQuote lost(2, ExitKind::LostCard, t0, charges(4000, 1, 50000, 50000));
    CHECK_EQ(lost.total().vnd(), 104000);

    // ===== Biên =====
    const ExitQuote monthlyFree(3, ExitKind::Normal, t0, charges(0, 0, 0, 0));   // thẻ tháng ra trong ngày
    CHECK_EQ(monthlyFree.total().vnd(), 0);
    const ExitQuote lostZeroPenalty(4, ExitKind::LostCard, t0, charges(4000, 0, 0, 0));   // policy cho phạt 0đ vẫn hợp lệ
    CHECK_EQ(lostZeroPenalty.total().vnd(), 4000);

    // ===== Cố tình vi phạm =====
    CHECK_THROWS(ExitQuote(0, ExitKind::Normal, t0, charges(4000, 0, 0, 0)), DomainError);        // sessionId 0
    CHECK_THROWS(ExitQuote(1, ExitKind::Normal, t0, charges(4000, -1, 0, 0)), DomainError);       // đêm âm
    CHECK_THROWS(ExitQuote(1, ExitKind::Normal, t0, charges(4000, 0, 50000, 0)), DomainError);    // 0 đêm mà có phí đêm
    CHECK_THROWS(ExitQuote(1, ExitKind::Normal, t0, charges(4000, 0, 0, 50000)), DomainError);    // ra thường mà bị phạt
    const auto kMax = std::numeric_limits<std::int64_t>::max();
    CHECK_THROWS(ExitQuote(1, ExitKind::LostCard, t0, charges(kMax, 0, 0, 1)), DomainError);     // tổng tràn số

    // ===== So sánh: == gồm quotedAt; sameChargesAs bỏ qua quotedAt =====
    const ExitQuote normalLater(1, ExitKind::Normal, t1, charges(4000, 0, 0, 0));
    CHECK(normal != normalLater);              // khác thời điểm báo giá
    CHECK(normal.sameChargesAs(normalLater));  // nhưng cùng tiền: confirmExit chấp nhận
    CHECK(normal == ExitQuote(1, ExitKind::Normal, t0, charges(4000, 0, 0, 0)));
    // Báo lúc 21:59, xác nhận sau 22:00:00 -> tính lại thành 1 đêm -> confirmExit phải từ chối
    const ExitQuote recomputed(1, ExitKind::Normal, DateTime(2026, 12, 16, 22, 0, 1), charges(4000, 1, 50000, 0));
    CHECK(!normal.sameChargesAs(recomputed));
    CHECK(!normal.sameChargesAs(lost));        // khác lượt, khác loại

    return testFailures() == 0 ? 0 : 1;
}