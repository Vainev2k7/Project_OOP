#include "domain/value/FeeSchedule.h"
#include "domain/common/DomainError.h"
#include "TestHarness.h"

using parking::DateTime;
using parking::DomainError;
using parking::FeeSchedule;
using parking::FeeScheduleSpec;
using parking::Money;
using parking::TimeOfDay;
using parking::VehicleType;

int test_quy_fee() {
    const FeeSchedule fee{FeeScheduleSpec{}};   // biểu phí mặc định của trường

    // ===== Hợp lệ: đọc đúng biểu phí README Mục 3.2 =====
    CHECK_EQ(fee.version(), 1);
    CHECK_EQ(fee.ticketFeeFor(VehicleType::Bicycle).vnd(), 1000);
    CHECK_EQ(fee.ticketFeeFor(VehicleType::Motorbike).vnd(), 4000);
    CHECK_EQ(fee.ticketFeeFor(VehicleType::Car).vnd(), 20000);
    CHECK_EQ(fee.monthlyFee().vnd(), 50000);
    CHECK_EQ(fee.overnightFee().vnd(), 50000);
    CHECK_EQ(fee.lostCardPenalty().vnd(), 50000);
    CHECK_EQ(fee.reissueFee().vnd(), 20000);
    CHECK_EQ(fee.gateCloseTime(), TimeOfDay(22, 0, 0));

    // ===== Biên: mốc đóng cổng (D3 ca #3) =====
    CHECK(fee.isEntryAllowed(DateTime(2026, 12, 16, 21, 59, 59)));
    CHECK(fee.isEntryAllowed(DateTime(2026, 12, 16, 22, 0, 0)));    // 22:00:00 được nhận
    CHECK(!fee.isEntryAllowed(DateTime(2026, 12, 16, 22, 0, 1)));   // 22:00:01 bị chặn
    CHECK(fee.isEntryAllowed(DateTime(2026, 12, 17, 0, 0, 0)));

    // ===== Biên: đếm đêm (D3 ca #10), vào 21:55 ngày 16 =====
    const DateTime in2155(2026, 12, 16, 21, 55, 0);
    CHECK_EQ(fee.countOvernights(in2155, DateTime(2026, 12, 16, 22, 0, 0)), 0);   // mốc == exit: không tính
    CHECK_EQ(fee.countOvernights(in2155, DateTime(2026, 12, 16, 22, 0, 1)), 1);
    CHECK_EQ(fee.countOvernights(in2155, DateTime(2026, 12, 17, 22, 0, 1)), 2);
    // Thêm
    CHECK_EQ(fee.countOvernights(DateTime(2026, 12, 16, 22, 0, 0), DateTime(2026, 12, 16, 22, 0, 1)), 1); // entry == mốc: tính
    CHECK_EQ(fee.countOvernights(DateTime(2026, 12, 16, 8, 0, 0), DateTime(2026, 12, 16, 17, 0, 0)), 0);  // trong ngày
    CHECK_EQ(fee.countOvernights(in2155, in2155), 0);                                                     // vào = ra
    CHECK_EQ(fee.countOvernights(DateTime(2024, 2, 27, 21, 0, 0), DateTime(2024, 3, 1, 21, 0, 0)), 3);    // qua 29/02
    CHECK_THROWS(fee.countOvernights(DateTime(2026, 12, 16, 22, 0, 1), in2155), DomainError);            // ra trước vào

    // Giờ đóng cổng là dữ liệu, không phải hằng số cứng
    FeeScheduleSpec early;
    early.gateCloseTime = TimeOfDay(21, 0, 0);
    const FeeSchedule earlyFee{early};
    CHECK(!earlyFee.isEntryAllowed(DateTime(2026, 12, 16, 21, 0, 1)));
    CHECK_EQ(earlyFee.countOvernights(DateTime(2026, 12, 16, 20, 0, 0), DateTime(2026, 12, 16, 21, 30, 0)), 1);

    // ===== Cố tình vi phạm =====
    FeeScheduleSpec bad;
    bad.version = 0;
    CHECK_THROWS(FeeSchedule{bad}, DomainError);

    bool negativeRejected = false;   // khoản âm bị chặn ngay ở Money, trước khi tới FeeSchedule
    try { FeeScheduleSpec s; s.carFee = Money(-1); } catch (const DomainError&) { negativeRejected = true; }
    CHECK(negativeRejected);

    bool badCloseRejected = false;   // giờ đóng cổng 24:00:00 bị chặn ngay ở TimeOfDay
    try { FeeScheduleSpec s; s.gateCloseTime = TimeOfDay(24, 0, 0); } catch (const DomainError&) { badCloseRejected = true; }
    CHECK(badCloseRejected);

    // ===== == và != =====
    CHECK(FeeSchedule{FeeScheduleSpec{}} == fee);
    FeeScheduleSpec v2spec;
    v2spec.version = 2;
    v2spec.motorbikeFee = Money(5000);
    CHECK(FeeSchedule{v2spec} != fee);

    // ===== Mô phỏng snapshot (D3 ca #9): đổi giá không ảnh hưởng lượt đã vào =====
    FeeSchedule current{FeeScheduleSpec{}};
    const FeeSchedule snapshot = current;   // lượt gửi copy biểu phí lúc xe vào
    current = FeeSchedule{v2spec};          // nhà trường đổi giá
    CHECK_EQ(snapshot.ticketFeeFor(VehicleType::Motorbike).vnd(), 4000);
    CHECK_EQ(snapshot.version(), 1);
    CHECK_EQ(current.ticketFeeFor(VehicleType::Motorbike).vnd(), 5000);
    CHECK_EQ(current.version(), 2);

    return testFailures() == 0 ? 0 : 1;
}