// MC2 (Pho): TicketCardPool, MonthlyPass, MonthlyPassRegistry, LifetimeTrace (ca #6, #7).
#include <string>
#include <vector>

#include "TestHarness.h"
#include "domain/common/DomainError.h"
#include "domain/common/LifetimeTrace.h"
#include "domain/entity/MonthlyPassRegistry.h"
#include "domain/entity/TicketCardPool.h"
#include "fakes/FakeClock.h"
#include "domain/value/DateTimeEpoch.h"

using namespace parking;

namespace {
constexpr long long kDay = 86400;
// Mốc cố định (ngày 0 = 1970-01-01 theo DateTime tạm); "ngày d lúc hh:mm:ss".
DateTime at(long long day, int h = 0, int m = 0, int s = 0) {
    return fromEpoch(day * kDay + h * 3600 + m * 60 + s);
}
}  // namespace

// ---------- TicketCardPool ----------
TEST_CASE(pool_constructor_vi_pham) {
    CHECK_THROWS(TicketCardPool(std::vector<std::string>{}), DomainError);
    CHECK_THROWS(TicketCardPool(std::vector<std::string>{"A", "A"}), DomainError);
    CHECK_THROWS(TicketCardPool(std::vector<std::string>{"A", ""}), DomainError);
}

TEST_CASE(pool_vong_doi_the) {
    TicketCardPool pool({"T1", "T2"});
    CHECK_EQ(pool.availableCount(), std::size_t(2));
    std::string a = pool.acquire();
    CHECK_EQ(a, std::string("T1"));
    CHECK(pool.stateOf("T1") == CardState::InUse);
    CHECK_EQ(pool.acquire(), std::string("T2"));
    CHECK_THROWS(pool.acquire(), DomainError);  // hết thẻ
    pool.release("T1");
    CHECK(pool.stateOf("T1") == CardState::Available);
    CHECK_EQ(pool.acquire(), std::string("T1"));  // tái sử dụng
}

TEST_CASE(pool_the_mat_khong_quay_lai) {
    TicketCardPool pool({"T1", "T2", "T3"});
    pool.acquireSpecific("T1");
    pool.invalidate("T1");  // mất khi đang dùng
    pool.invalidate("T2");  // vô hiệu khi đang sẵn dùng
    CHECK_EQ(pool.invalidatedCount(), std::size_t(2));
    CHECK_THROWS(pool.release("T1"), DomainError);          // Invalidated không trả về kho
    CHECK_THROWS(pool.acquireSpecific("T2"), DomainError);  // không cấp lại
    CHECK_THROWS(pool.invalidate("T1"), DomainError);       // không vô hiệu 2 lần
    CHECK_EQ(pool.acquire(), std::string("T3"));            // chỉ còn T3
    CHECK_THROWS(pool.acquire(), DomainError);
}

TEST_CASE(pool_thao_tac_sai_khong_doi_trang_thai) {
    TicketCardPool pool({"T1"});
    CHECK_THROWS(pool.release("T1"), DomainError);  // chưa InUse
    CHECK_THROWS(pool.release("X"), DomainError);   // không thuộc kho
    CHECK_THROWS(pool.stateOf("X"), DomainError);
    CHECK(pool.stateOf("T1") == CardState::Available);
    CHECK_EQ(pool.availableCount() + pool.inUseCount() + pool.invalidatedCount(), pool.totalCount());
}

// ---------- MonthlyPass ----------
TEST_CASE(pass_het_han_dung_bien_23_59_59) {
    MonthlyPass p("MP-0001", "59X1-12345", at(10, 8, 30));  // đăng ký ngày 10 lúc 08:30
    CHECK(p.covers(at(10, 0, 0, 0)));        // đầu ngày cấp
    CHECK(p.covers(at(39, 23, 59, 59)));     // ngày thứ 30 lúc 23:59:59 còn hạn
    CHECK(!p.covers(at(40, 0, 0, 0)));       // 00:00:00 ngày 31 đã hết
    CHECK(!p.covers(at(9, 23, 59, 59)));     // trước ngày cấp
}

TEST_CASE(pass_vi_pham_cam_ket) {
    CHECK_THROWS(MonthlyPass("", "59X1", at(1)), DomainError);
    CHECK_THROWS(MonthlyPass("MP-1", "", at(1)), DomainError);
    CHECK_THROWS(MonthlyPass("MP-1", "59X1", at(1), at(5, 12)), DomainError);        // hạn không phải 23:59:59
    CHECK_THROWS(MonthlyPass("MP-1", "59X1", at(5), at(4, 23, 59, 59)), DomainError);  // hạn < bắt đầu
}

TEST_CASE(pass_gia_han_noi_tiep_va_sau_het_han) {
    MonthlyPass p("MP-0001", "59X1", at(0));  // hạn 23:59:59 ngày 29
    p.renew(at(20));                           // còn hạn -> nối tiếp 30 ngày
    CHECK(p.covers(at(59, 23, 59, 59)));
    CHECK(!p.covers(at(60)));

    MonthlyPass q("MP-0002", "59X2", at(0));
    q.renew(at(100, 9));                       // đã hết hạn -> 30 ngày kể từ ngày gia hạn
    CHECK(q.covers(at(100, 0)));
    CHECK(q.covers(at(129, 23, 59, 59)));
    CHECK(!q.covers(at(130)));
    CHECK(!q.covers(at(50)));                  // khoảng trống giữa hai kỳ không được phủ
}

TEST_CASE(pass_khoa_la_trang_thai_cuoi) {
    MonthlyPass p("MP-0001", "59X1", at(0));
    p.lock();
    CHECK(p.status() == PassStatus::Locked);
    CHECK_THROWS(p.lock(), DomainError);
    CHECK_THROWS(p.renew(at(1)), DomainError);
    CHECK(p.status() == PassStatus::Locked);
}

// ---------- MonthlyPassRegistry ----------
TEST_CASE(registry_dang_ky_va_trung_bien_so) {
    MonthlyPassRegistry reg;
    const MonthlyPass& p = reg.registerPass("59X1", at(0));
    CHECK_EQ(p.code(), std::string("MP-0001"));
    CHECK_THROWS(reg.registerPass("59X1", at(5)), DomainError);  // đã có thẻ còn hạn
    CHECK_EQ(reg.size(), std::size_t(1));
    CHECK_NOTHROW(reg.registerPass("59X2", at(5)));              // biển khác thì được
    CHECK_NOTHROW(reg.registerPass("59X1", at(30)));             // thẻ cũ hết hạn -> đăng ký lại được
    CHECK_THROWS(reg.registerPass("", at(0)), DomainError);
    CHECK_EQ(reg.size(), std::size_t(3));                         // lần lỗi không để lại gì
    CHECK(reg.findValidByPlate("59X1", at(30)) != nullptr);
    CHECK_EQ(reg.findValidByPlate("59X1", at(30))->code(), std::string("MP-0003"));
    CHECK(reg.findValidByPlate("59X9", at(0)) == nullptr);
}

TEST_CASE(registry_gia_han) {
    MonthlyPassRegistry reg;
    reg.registerPass("59X1", at(0));
    CHECK_NOTHROW(reg.renewPass("MP-0001", at(10)));
    CHECK(reg.find("MP-0001")->covers(at(59, 23, 59, 59)));
    CHECK_THROWS(reg.renewPass("MP-9999", at(10)), DomainError);
}

// Khóa lỗi: gia hạn thẻ cũ không được tạo ra hai thẻ còn hạn cho cùng một biển số.
TEST_CASE(registry_gia_han_khong_tao_hai_the_cung_bien_so) {
    MonthlyPassRegistry reg;
    reg.registerPass("59X1", at(0));                  // MP-0001, hết hạn cuối ngày 29
    reg.registerPass("59X2", at(0));                  // MP-0002, biển khác
    reg.registerPass("59X1", at(30));                 // MP-0003: thẻ cũ đã hết hạn nên được đăng ký lại
    DateTime oldTo = reg.find("MP-0001")->validTo();
    CHECK_THROWS(reg.renewPass("MP-0001", at(31)), DomainError);  // MP-0003 đang còn hạn
    CHECK(reg.find("MP-0001")->validTo() == oldTo);              // không đổi gì sau khi ném
    CHECK(!reg.find("MP-0001")->covers(at(31)));
    CHECK_NOTHROW(reg.renewPass("MP-0003", at(31)));             // gia hạn chính thẻ đang dùng: được
    CHECK_NOTHROW(reg.renewPass("MP-0002", at(31)));             // biển khác không bị ảnh hưởng
    CHECK_EQ(reg.size(), std::size_t(3));
}

TEST_CASE(registry_bao_mat_the_ma_khong_cap_lai) {
    MonthlyPassRegistry reg;
    const MonthlyPass& oldPass = reg.registerPass("59X1", at(0));
    const MonthlyPass* oldAddr = &oldPass;
    DateTime oldTo = oldPass.validTo();

    const MonthlyPass& fresh = reg.reportLost("MP-0001", at(3));
    CHECK_EQ(fresh.code(), std::string("MP-0002"));
    CHECK(fresh.validTo() == oldTo);                     // giữ nguyên ngày hết hạn
    CHECK(fresh.isActive());
    CHECK(reg.find("MP-0001") == oldAddr);               // thẻ cũ vẫn còn, cùng địa chỉ
    CHECK(reg.find("MP-0001")->status() == PassStatus::Locked);
    CHECK_EQ(reg.size(), std::size_t(2));
    CHECK_EQ(reg.findValidByPlate("59X1", at(3))->code(), std::string("MP-0002"));

    CHECK_THROWS(reg.reportLost("MP-0001", at(4)), DomainError);  // đã khóa
    CHECK_THROWS(reg.renewPass("MP-0001", at(4)), DomainError);
    CHECK_THROWS(reg.reportLost("MP-0042", at(4)), DomainError);
    CHECK_EQ(reg.size(), std::size_t(2));
    CHECK_EQ(reg.registerPass("59X7", at(4)).code(), std::string("MP-0003"));  // mã không bị cấp lại
}

TEST_CASE(registry_bao_mat_the_het_han_bi_tu_choi) {
    MonthlyPassRegistry reg;
    reg.registerPass("59X1", at(0));
    CHECK_THROWS(reg.reportLost("MP-0001", at(30)), DomainError);
    CHECK(reg.find("MP-0001")->isActive());  // không bị khóa nửa chừng
    CHECK_EQ(reg.size(), std::size_t(1));
}

// Kịch bản lifetime log MC2: MP-0001 -> mất -> MP-0002 -> kết thúc scope.
TEST_CASE(lifetime_log_kich_ban_mat_the) {
    std::vector<std::string> log;
    LifetimeTrace::setSink([&log](const std::string& line) { log.push_back(line); });
    {
        MonthlyPassRegistry reg;
        reg.registerPass("59X1-12345", at(0));
        reg.reportLost("MP-0001", at(1));
    }
    LifetimeTrace::clearSink();

    CHECK_EQ(log.size(), std::size_t(5));
    if (log.size() == 5) {
        CHECK_EQ(log[0], std::string("[CREATE] MonthlyPass code=MP-0001"));
        CHECK_EQ(log[1], std::string("[CREATE] MonthlyPass code=MP-0002"));
        CHECK_EQ(log[2], std::string("[LOCK  ] MonthlyPass code=MP-0001 status=Locked"));
        CHECK_EQ(log[3].substr(0, 9), std::string("[DESTROY]"));
        CHECK_EQ(log[4].substr(0, 9), std::string("[DESTROY]"));
    }
    // Không có sink: ghi log là no-op, không ném.
    CHECK_NOTHROW(MonthlyPass("MP-X", "59X1", at(0)));
}

TEST_CASE(pass_covers_dung_voi_fake_clock) {
    fake::FakeClock clock(at(0, 12));
    MonthlyPass p("MP-0001", "59X1", clock.now());
    // Chỉ dùng FakeClock(DateTime) + now() (có ở cả hai bản FakeClock); mỗi mốc là một đồng hồ mới.
    fake::FakeClock lastSecond(at(29, 23, 59, 59));
    CHECK(p.covers(lastSecond.now()));
    fake::FakeClock nextDay(at(30));  // 00:00:00 ngày 31
    CHECK(!p.covers(nextDay.now()));
}

int test_pho_mc2() {
    RUN_TEST(pool_constructor_vi_pham);
    RUN_TEST(pool_vong_doi_the);
    RUN_TEST(pool_the_mat_khong_quay_lai);
    RUN_TEST(pool_thao_tac_sai_khong_doi_trang_thai);
    RUN_TEST(pass_het_han_dung_bien_23_59_59);
    RUN_TEST(pass_vi_pham_cam_ket);
    RUN_TEST(pass_gia_han_noi_tiep_va_sau_het_han);
    RUN_TEST(pass_khoa_la_trang_thai_cuoi);
    RUN_TEST(registry_dang_ky_va_trung_bien_so);
    RUN_TEST(registry_gia_han);
    RUN_TEST(registry_gia_han_khong_tao_hai_the_cung_bien_so);
    RUN_TEST(registry_bao_mat_the_ma_khong_cap_lai);
    RUN_TEST(registry_bao_mat_the_het_han_bi_tu_choi);
    RUN_TEST(lifetime_log_kich_ban_mat_the);
    RUN_TEST(pass_covers_dung_voi_fake_clock);
    return 0;
}
