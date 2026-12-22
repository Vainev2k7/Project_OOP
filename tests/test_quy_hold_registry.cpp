#include "domain/entity/HoldRegistry.h"
#include "domain/common/DomainError.h"
#include "TestHarness.h"

#include <memory>
#include <string>
#include <type_traits>

using parking::DateTime;
using parking::DomainError;
using parking::HoldId;
using parking::HoldRegistry;
using parking::HoldStatus;
using parking::SecurityHold;
using parking::SessionId;

static_assert(!std::is_copy_constructible<HoldRegistry>::value, "HoldRegistry không được copy");
static_assert(!std::is_copy_assignable<HoldRegistry>::value, "HoldRegistry không được gán copy");

int test_quy_hold_registry() {
    const DateTime t0(2026, 12, 16, 9, 0, 0);
    const DateTime t1(2026, 12, 16, 9, 30, 0);
    const DateTime t2(2026, 12, 16, 10, 0, 0);
    const DateTime before(2026, 12, 16, 8, 0, 0);

    // ===== Hợp lệ: cấp số hiệu tăng dần =====
    {
        HoldRegistry reg;
        CHECK_EQ(reg.placeHold(1, "Lý do A", "Bảo vệ A", t0), HoldId{1});
        CHECK_EQ(reg.placeHold(2, "Lý do B", "Bảo vệ A", t0), HoldId{2});
        CHECK_EQ(reg.activeHolds().size(), std::size_t{2});
        CHECK(reg.hasActiveHold(1));
        CHECK(!reg.hasActiveHold(3));
        CHECK(reg.activeHoldOf(3) == nullptr);
    }

    // ===== Con trỏ quan sát không treo khi vector cấp phát lại (chạy dưới ASan) =====
    {
        HoldRegistry reg;
        reg.placeHold(1, "Lý do", "Bảo vệ A", t0);
        const SecurityHold* first = reg.activeHoldOf(1);
        for (SessionId sid = 2; sid <= 101; ++sid) reg.placeHold(sid, "Lý do", "Bảo vệ A", t0);
        CHECK(first == reg.activeHoldOf(1));      // vẫn đúng địa chỉ cũ
        CHECK_EQ(first->sessionId(), SessionId{1});
        CHECK_EQ(first->reason(), std::string("Lý do"));
    }

    // ===== Cố tình vi phạm: lập trùng, lý do rỗng (số hiệu không bị tiêu hao) =====
    {
        HoldRegistry reg;
        reg.placeHold(1, "Lý do", "Bảo vệ A", t0);
        CHECK_THROWS(reg.placeHold(1, "Lý do khác", "Bảo vệ B", t1), DomainError);
        CHECK_EQ(reg.allHolds().size(), std::size_t{1});            // sổ không đổi kích thước
        CHECK_THROWS(reg.placeHold(2, "   ", "Bảo vệ A", t0), DomainError);
        CHECK_EQ(reg.allHolds().size(), std::size_t{1});
        CHECK_EQ(reg.placeHold(2, "Lý do", "Bảo vệ A", t0), HoldId{2});   // vẫn là 2, không phải 3
    }

    // ===== Gỡ lệnh và lập lại sau khi gỡ (D3 ca #12, kịch bản H-1, H-2) =====
    {
        HoldRegistry reg;
        reg.placeHold(1, "Nghi xe trộm", "Bảo vệ A", t0);   // H-1

        CHECK_THROWS(reg.liftHold(1, "Trưởng ca", "Ghi chú", before), DomainError);  // gỡ trước lúc lập
        CHECK(reg.hasActiveHold(1));                                                // lệnh còn Active
        CHECK_THROWS(reg.liftHold(9, "Trưởng ca", "Ghi chú", t1), DomainError);      // lượt không có lệnh

        reg.liftHold(1, "Trưởng ca", "Đã xác minh", t1);
        CHECK(!reg.hasActiveHold(1));
        CHECK_THROWS(reg.liftHold(1, "Trưởng ca", "Gỡ lại", t2), DomainError);      // gỡ lần 2
        CHECK_EQ(reg.activeHolds().size(), std::size_t{0});

        CHECK_EQ(reg.placeHold(1, "Phát hiện mới", "Bảo vệ B", t2), HoldId{2});   // H-2: lập lại được
        const auto history = reg.historyOf(1);
        CHECK_EQ(history.size(), std::size_t{2});
        CHECK(history[0]->status() == HoldStatus::Lifted);   // H-1 vẫn còn làm lịch sử
        CHECK(history[1]->status() == HoldStatus::Active);
        CHECK(reg.activeHoldOf(1) == history[1]);
    }

    // ===== restoreHold (D3 ca #8) =====
    {
        HoldRegistry reg;
        auto lifted = std::make_unique<SecurityHold>(5, 3, "Lý do cũ", "Bảo vệ A", t0);
        lifted->lift("Trưởng ca", "Đã xử lý", t1);
        reg.restoreHold(std::move(lifted));
        reg.restoreHold(std::make_unique<SecurityHold>(7, 3, "Lý do mới", "Bảo vệ B", t2));

        CHECK_EQ(reg.allHolds().size(), std::size_t{2});
        CHECK(reg.hasActiveHold(3));
        CHECK_EQ(reg.activeHoldOf(3)->holdId(), HoldId{7});

        // Từ chối: Active trùng lượt, trùng mã lệnh, con trỏ rỗng
        CHECK_THROWS(reg.restoreHold(std::make_unique<SecurityHold>(8, 3, "Lý do", "Bảo vệ A", t2)), DomainError);
        CHECK_THROWS(reg.restoreHold(std::make_unique<SecurityHold>(5, 4, "Lý do", "Bảo vệ A", t2)), DomainError);
        CHECK_THROWS(reg.restoreHold(nullptr), DomainError);
        CHECK_EQ(reg.allHolds().size(), std::size_t{2});

        // Lệnh lập sau khi nạp nhận số hiệu tiếp theo, không trùng số đã nạp
        CHECK_EQ(reg.placeHold(4, "Lý do", "Bảo vệ A", t2), HoldId{8});
    }

    return testFailures() == 0 ? 0 : 1;
}