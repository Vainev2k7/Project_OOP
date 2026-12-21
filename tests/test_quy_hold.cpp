#include "domain/entity/SecurityHold.h"
#include "domain/common/DomainError.h"
#include "TestHarness.h"

#include <string>
#include <type_traits>

using parking::DateTime;
using parking::DomainError;
using parking::HoldStatus;
using parking::SecurityHold;

// Entity không copy được: kiểm tra ngay lúc biên dịch.
static_assert(!std::is_copy_constructible<SecurityHold>::value, "SecurityHold không được copy");
static_assert(!std::is_copy_assignable<SecurityHold>::value, "SecurityHold không được gán copy");

int test_quy_hold() {
    const DateTime t0(2026, 12, 16, 9, 0, 0);
    const DateTime t1(2026, 12, 16, 9, 30, 0);
    const DateTime before(2026, 12, 16, 8, 59, 59);

    // ===== Hợp lệ: tạo lệnh =====
    SecurityHold hold(1, 7, "  Nghi xe trộm  ", "Bảo vệ A", t0);
    CHECK_EQ(hold.holdId(), 1u);
    CHECK_EQ(hold.sessionId(), 7u);
    CHECK_EQ(hold.reason(), std::string("Nghi xe trộm"));   // đã được trim
    CHECK_EQ(hold.createdBy(), std::string("Bảo vệ A"));
    CHECK(hold.createdAt() == t0);
    CHECK(hold.isActive());
    CHECK(hold.status() == HoldStatus::Active);
    CHECK_THROWS(hold.liftInfo(), DomainError);              // chưa gỡ thì chưa có thông tin gỡ

    // ===== Cố tình vi phạm: constructor =====
    CHECK_THROWS(SecurityHold(0, 7, "Lý do", "Bảo vệ A", t0), DomainError);
    CHECK_THROWS(SecurityHold(1, 0, "Lý do", "Bảo vệ A", t0), DomainError);
    CHECK_THROWS(SecurityHold(1, 7, "   ", "Bảo vệ A", t0), DomainError);
    CHECK_THROWS(SecurityHold(1, 7, "Lý do", "", t0), DomainError);

    // ===== Cố tình vi phạm: lift sai -> trạng thái giữ nguyên (strong guarantee) =====
    CHECK_THROWS(hold.lift("Trưởng ca", "Đã xác minh", before), DomainError);   // gỡ trước lúc lập
    CHECK(hold.isActive());
    CHECK_THROWS(hold.lift("   ", "Đã xác minh", t1), DomainError);             // người gỡ rỗng
    CHECK(hold.isActive());
    CHECK_THROWS(hold.lift("Trưởng ca", "", t1), DomainError);                  // ghi chú rỗng
    CHECK(hold.isActive());
    CHECK_THROWS(hold.liftInfo(), DomainError);

    // ===== Hợp lệ: gỡ lệnh =====
    hold.lift("  Trưởng ca  ", "Đã xác minh chủ xe", t1);
    CHECK(!hold.isActive());
    CHECK(hold.status() == HoldStatus::Lifted);
    CHECK_EQ(hold.liftInfo().liftedBy, std::string("Trưởng ca"));
    CHECK_EQ(hold.liftInfo().liftNote, std::string("Đã xác minh chủ xe"));
    CHECK(hold.liftInfo().liftedAt == t1);

    // ===== Cố tình vi phạm: gỡ lần 2 bị từ chối, thông tin gỡ cũ không đổi =====
    CHECK_THROWS(hold.lift("Người khác", "Gỡ lại", DateTime(2026, 12, 16, 10, 0, 0)), DomainError);
    CHECK_EQ(hold.liftInfo().liftedBy, std::string("Trưởng ca"));
    CHECK(hold.liftInfo().liftedAt == t1);

    // ===== Biên: gỡ đúng thời điểm lập là hợp lệ =====
    SecurityHold sameTime(2, 8, "Lý do", "Bảo vệ B", t0);
    CHECK_NOTHROW(sameTime.lift("Trưởng ca", "Gỡ ngay", t0));
    CHECK(!sameTime.isActive());

    return testFailures() == 0 ? 0 : 1;
}