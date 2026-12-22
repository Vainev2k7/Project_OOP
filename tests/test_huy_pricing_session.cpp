// Test riêng của Huy: IPricingPolicy (Ticket/MonthlyPass), ParkingSession, SessionRegistry, OvernightScanner
// và phần Huy trong ParkingLot (updateFeeSchedule, currentFee, scanOvernight). Chỉ dùng fake, không I/O thật.
#include <memory>
#include <optional>
#include <string>

#include "TestHarness.h"
#include "domain/ParkingLot.h"
#include "domain/common/DomainError.h"
#include "domain/entity/MonthlyPass.h"
#include "domain/entity/ParkingSession.h"
#include "domain/entity/SessionRegistry.h"
#include "domain/pricing/MonthlyPassPricingPolicy.h"
#include "domain/pricing/TicketPricingPolicy.h"
#include "domain/service/OvernightScanner.h"
#include "fakes/FakeClock.h"
#include "fakes/InMemoryStorage.h"
#include "fakes/RecordingNotifier.h"

using namespace parking;

namespace {

DateTime at(int day, int h, int m = 0, int s = 0) { return DateTime(2026, 12, day, h, m, s); }

const FeeSchedule& defaultFee() {
    static const FeeSchedule fee{FeeScheduleSpec{}};
    return fee;
}

std::unique_ptr<const IPricingPolicy> ticketPolicy() { return std::make_unique<TicketPricingPolicy>(); }

ParkingSession makeSession(SessionId id, VehicleType v, ZoneType z, CardKind k, const std::string& code,
                           std::optional<std::string> plate, DateTime entry,
                           std::unique_ptr<const IPricingPolicy> policy = ticketPolicy()) {
    std::optional<LicensePlate> p;
    if (plate) p = LicensePlate(*plate);
    return ParkingSession(id, v, z, k, code, p, entry, defaultFee(), std::move(policy));
}

std::unique_ptr<ParkingSession> motorbike(SessionId id, const std::string& card, const std::string& plate,
                                          DateTime entry) {
    return std::make_unique<ParkingSession>(
        makeSession(id, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, card, plate, entry));
}

}  // namespace

// ---------- MC3: đa hình cách tính phí ----------

TEST_CASE(ticket_policy_theo_loai_xe) {
    TicketPricingPolicy p;
    CHECK_EQ(p.key(), std::string("ticket"));
    CHECK_EQ(p.baseFee({VehicleType::Bicycle, at(16, 8), at(16, 9), defaultFee()}).vnd(), 1000);
    CHECK_EQ(p.baseFee({VehicleType::Motorbike, at(16, 8), at(16, 9), defaultFee()}).vnd(), 4000);
    CHECK_EQ(p.baseFee({VehicleType::Car, at(16, 8), at(16, 9), defaultFee()}).vnd(), 20000);
    // Phí lượt không phụ thuộc thời gian gửi
    CHECK_EQ(p.baseFee({VehicleType::Car, at(16, 8), at(20, 8), defaultFee()}).vnd(), 20000);
}

TEST_CASE(ticket_policy_dung_bieu_phi_trong_ngu_canh) {
    FeeScheduleSpec spec;
    spec.motorbikeFee = Money(7000);
    const FeeSchedule custom{spec};
    TicketPricingPolicy p;
    CHECK_EQ(p.baseFee({VehicleType::Motorbike, at(16, 8), at(16, 9), custom}).vnd(), 7000);
}

TEST_CASE(monthly_policy_mien_phi_khi_the_con_hieu_luc) {
    MonthlyPass pass("MP-1", "59X1-11111", at(1, 0));  // hiệu lực ngày 1 -> 23:59:59 ngày 30
    MonthlyPassPricingPolicy p(pass);
    CHECK_EQ(p.key(), std::string("monthly_pass"));
    CHECK_EQ(p.baseFee({VehicleType::Motorbike, at(5, 8), at(10, 8), defaultFee()}).vnd(), 0);
    CHECK_EQ(p.baseFee({VehicleType::Motorbike, at(5, 8), at(30, 23, 59, 59), defaultFee()}).vnd(), 0);  // biên cuối
}

TEST_CASE(monthly_policy_tinh_phi_luot_khi_het_han_hoac_bi_khoa) {
    MonthlyPass pass("MP-1", "59X1-11111", at(1, 0));
    MonthlyPassPricingPolicy p(pass);
    // Hết hạn: 00:00:00 ngày 31 đã hết hiệu lực (D3 §1.3)
    CHECK_EQ(p.baseFee({VehicleType::Motorbike, at(5, 8), DateTime(2026, 12, 31, 0, 0, 0), defaultFee()}).vnd(), 4000);
    // Báo mất -> khóa: không còn miễn phí dù còn hạn
    pass.lock();
    CHECK_EQ(p.baseFee({VehicleType::Motorbike, at(5, 8), at(10, 8), defaultFee()}).vnd(), 4000);
}

// ---------- ParkingSession: cam kết ----------

TEST_CASE(session_hop_le_va_trang_thai_ban_dau) {
    ParkingSession s = makeSession(1, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, "T-1",
                                   std::string("59X1-11111"), at(16, 8));
    CHECK_EQ(s.id(), SessionId(1));
    CHECK(s.isOpen());
    CHECK(s.status() == SessionStatus::Open);
    CHECK(!s.exitTime().has_value());
    CHECK(!s.finalQuote().has_value());
    CHECK_EQ(s.policyKey(), std::string("ticket"));
    CHECK_THROWS(s.exitReason(), DomainError);  // chưa đóng
}

TEST_CASE(session_vi_pham_cam_ket_bi_chan) {
    const std::string plate = "59X1-11111";
    // (1) id > 0, mã thẻ không rỗng, policy khác null
    CHECK_THROWS(makeSession(0, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, "T", plate, at(16, 8)),
                 DomainError);
    CHECK_THROWS(makeSession(1, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, "", plate, at(16, 8)),
                 DomainError);
    CHECK_THROWS(makeSession(1, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, "T", plate, at(16, 8),
                             nullptr),
                 DomainError);
    // (2) xe đạp: không biển số, chỉ thẻ lượt; xe máy/ô tô bắt buộc có biển số
    CHECK_THROWS(makeSession(1, VehicleType::Bicycle, ZoneType::Bicycle, CardKind::Ticket, "T", plate, at(16, 8)),
                 DomainError);
    CHECK_THROWS(makeSession(1, VehicleType::Bicycle, ZoneType::Bicycle, CardKind::MonthlyPass, "T", std::nullopt,
                             at(16, 8)),
                 DomainError);
    CHECK_THROWS(makeSession(1, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, "T", std::nullopt,
                             at(16, 8)),
                 DomainError);
    CHECK_THROWS(makeSession(1, VehicleType::Car, ZoneType::Car, CardKind::Ticket, "T", std::nullopt, at(16, 8)),
                 DomainError);
    // (3) thẻ tháng chỉ cho xe máy
    CHECK_THROWS(makeSession(1, VehicleType::Car, ZoneType::Car, CardKind::MonthlyPass, "T", plate, at(16, 8)),
                 DomainError);
    // (4) phân khu khớp loại xe
    CHECK_THROWS(makeSession(1, VehicleType::Car, ZoneType::Motorbike, CardKind::Ticket, "T", plate, at(16, 8)),
                 DomainError);
    CHECK_THROWS(makeSession(1, VehicleType::Bicycle, ZoneType::Car, CardKind::Ticket, "T", std::nullopt, at(16, 8)),
                 DomainError);
    CHECK_THROWS(makeSession(1, VehicleType::Motorbike, ZoneType::Bicycle, CardKind::Ticket, "T", plate, at(16, 8)),
                 DomainError);
    // (5) giờ vào sau giờ đóng cổng
    CHECK_THROWS(makeSession(1, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, "T", plate,
                             at(16, 22, 0, 1)),
                 DomainError);
}

TEST_CASE(session_xe_may_duoc_dieu_tiet_sang_khu_o_to) {
    CHECK_NOTHROW(makeSession(1, VehicleType::Motorbike, ZoneType::Car, CardKind::Ticket, "T", std::string("59X1-11111"),
                              at(16, 8)));
    CHECK_NOTHROW(makeSession(2, VehicleType::Bicycle, ZoneType::Bicycle, CardKind::Ticket, "T2", std::nullopt,
                              at(16, 22, 0, 0)));  // đúng 22:00:00 vẫn được nhận
}

// ---------- ParkingSession: báo giá & đóng lượt ----------

TEST_CASE(session_bao_gia_trong_ngay_va_qua_dem) {
    ParkingSession s = makeSession(1, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, "T-1",
                                   std::string("59X1-11111"), at(16, 8));
    ExitQuote q0 = s.quoteAt(at(16, 17), ExitReason::Normal);
    CHECK_EQ(q0.baseFee().vnd(), 4000);
    CHECK_EQ(q0.nights(), 0);
    CHECK_EQ(q0.overnightFee().vnd(), 0);
    CHECK_EQ(q0.total().vnd(), 4000);

    ExitQuote q2 = s.quoteAt(at(18, 9), ExitReason::Normal);  // qua 22:00 ngày 16 và 17
    CHECK_EQ(q2.nights(), 2);
    CHECK_EQ(q2.overnightFee().vnd(), 100000);
    CHECK_EQ(q2.total().vnd(), 104000);

    CHECK_EQ(s.overnightCount(at(16, 22, 0, 0)), 0);  // mốc == giờ kiểm tra: chưa tính
    CHECK_EQ(s.overnightCount(at(16, 22, 0, 1)), 1);
}

TEST_CASE(session_mat_the_luot_bi_phat) {
    ParkingSession s = makeSession(1, VehicleType::Car, ZoneType::Car, CardKind::Ticket, "T-1",
                                   std::string("51A-12345"), at(16, 8));
    ExitQuote q = s.quoteAt(at(16, 10), ExitReason::LostTicketCard);
    CHECK_EQ(q.penalty().vnd(), 50000);
    CHECK_EQ(q.total().vnd(), 20000 + 50000);
}

TEST_CASE(session_mat_the_luot_khong_ap_dung_cho_the_thang) {
    MonthlyPass pass("MP-1", "59X1-11111", at(1, 0));
    ParkingSession s = makeSession(1, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::MonthlyPass, "MP-1",
                                   std::string("59X1-11111"), at(16, 8),
                                   std::make_unique<MonthlyPassPricingPolicy>(pass));
    CHECK_EQ(s.policyKey(), std::string("monthly_pass"));
    CHECK_THROWS(s.quoteAt(at(16, 10), ExitReason::LostTicketCard), DomainError);
    CHECK_EQ(s.quoteAt(at(16, 10), ExitReason::Normal).baseFee().vnd(), 0);
}

TEST_CASE(session_thoi_diem_khong_hop_le) {
    ParkingSession s = makeSession(1, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, "T-1",
                                   std::string("59X1-11111"), at(16, 8));
    CHECK_THROWS(s.quoteAt(at(16, 7, 59, 59), ExitReason::Normal), DomainError);
    CHECK_THROWS(s.overnightCount(at(16, 7)), DomainError);
    CHECK_NOTHROW(s.quoteAt(at(16, 8), ExitReason::Normal));  // ra đúng lúc vào: hợp lệ
}

TEST_CASE(session_dong_mot_chieu_va_bat_bien) {
    ParkingSession s = makeSession(1, VehicleType::Motorbike, ZoneType::Motorbike, CardKind::Ticket, "T-1",
                                   std::string("59X1-11111"), at(16, 8));
    ExitQuote q = s.quoteAt(at(16, 17), ExitReason::Normal);
    // Báo giá của lượt khác bị chặn, trạng thái không đổi
    ExitQuote other(2, ExitReason::Normal, at(16, 17), ExitCharges{Money(4000), 0, Money(0), Money(0)});
    CHECK_THROWS(s.close(other), DomainError);
    CHECK(s.isOpen());

    s.close(q);
    CHECK(!s.isOpen());
    CHECK(s.exitTime().has_value());
    CHECK(*s.exitTime() == at(16, 17));
    CHECK(s.finalQuote()->sameChargesAs(q));
    CHECK(s.exitReason() == ExitReason::Normal);
    // Đã đóng: không đóng lại, không báo giá
    CHECK_THROWS(s.close(q), DomainError);
    CHECK_THROWS(s.quoteAt(at(16, 18), ExitReason::Normal), DomainError);
}

// ---------- SessionRegistry ----------

TEST_CASE(registry_them_va_tra_cuu) {
    SessionRegistry reg;
    CHECK_EQ(reg.nextId(), SessionId(1));
    reg.addOpen(motorbike(1, "T-1", "59X1-11111", at(16, 8)));
    CHECK_EQ(reg.nextId(), SessionId(2));
    CHECK(reg.isOpen(1));
    CHECK(reg.findById(1) != nullptr);
    CHECK(reg.findById(99) == nullptr);
    CHECK(reg.findOpenByPlate(LicensePlate("59X1-11111")) != nullptr);
    CHECK(reg.findOpenByPlate(LicensePlate("59X1-22222")) == nullptr);
    CHECK(reg.findOpenByCard(CardKind::Ticket, "T-1") != nullptr);
    CHECK(reg.findOpenByCard(CardKind::MonthlyPass, "T-1") == nullptr);  // khác loại thẻ
    CHECK_EQ(reg.openSessions().size(), std::size_t(1));
    CHECK_EQ(reg.openCountInZone(ZoneType::Motorbike), std::size_t(1));
    CHECK_EQ(reg.openCountInZone(ZoneType::Car), std::size_t(0));
}

TEST_CASE(registry_chan_vi_pham_va_khong_doi_trang_thai) {
    SessionRegistry reg;
    reg.addOpen(motorbike(1, "T-1", "59X1-11111", at(16, 8)));
    CHECK_THROWS(reg.addOpen(nullptr), DomainError);
    CHECK_THROWS(reg.addOpen(motorbike(5, "T-2", "59X1-22222", at(16, 8))), DomainError);   // id không khớp nextId
    CHECK_THROWS(reg.addOpen(motorbike(2, "T-1", "59X1-22222", at(16, 8))), DomainError);   // trùng mã thẻ
    CHECK_THROWS(reg.addOpen(motorbike(2, "T-2", "59X1-11111", at(16, 8))), DomainError);   // trùng biển số
    CHECK_EQ(reg.nextId(), SessionId(2));  // các lần thất bại không làm nextId nhảy
    CHECK_EQ(reg.allSessions().size(), std::size_t(1));
}

TEST_CASE(registry_dong_luot_giai_phong_the_va_bien_so) {
    SessionRegistry reg;
    reg.addOpen(motorbike(1, "T-1", "59X1-11111", at(16, 8)));
    const ParkingSession* s = reg.findById(1);
    ExitQuote q = s->quoteAt(at(16, 17), ExitReason::Normal);
    CHECK_THROWS(reg.close(77, q), DomainError);  // không có lượt

    reg.close(1, q);
    CHECK(!reg.isOpen(1));
    CHECK(reg.findById(1) != nullptr);  // lượt đóng vẫn lưu trong lịch sử
    CHECK(reg.findOpenByPlate(LicensePlate("59X1-11111")) == nullptr);
    CHECK(reg.findOpenByCard(CardKind::Ticket, "T-1") == nullptr);
    CHECK_EQ(reg.openSessions().size(), std::size_t(0));
    CHECK_EQ(reg.allSessions().size(), std::size_t(1));
    // Biển số và mã thẻ dùng lại được cho lượt mới, id vẫn tăng dần
    CHECK_NOTHROW(reg.addOpen(motorbike(2, "T-1", "59X1-11111", at(17, 8))));
    CHECK_EQ(reg.nextId(), SessionId(3));
    // Đóng lần hai bị chặn (lượt đã đóng bất biến)
    CHECK_THROWS(reg.close(1, q), DomainError);
}

TEST_CASE(registry_khoi_phuc_cap_nhat_nextid) {
    SessionRegistry reg;
    reg.addRestored(motorbike(7, "T-7", "59X1-77777", at(16, 8)));
    CHECK_EQ(reg.nextId(), SessionId(8));
    CHECK_THROWS(reg.addRestored(motorbike(7, "T-8", "59X1-88888", at(16, 8))), DomainError);   // trùng id
    CHECK_THROWS(reg.addRestored(motorbike(9, "T-7", "59X1-88888", at(16, 8))), DomainError);   // trùng thẻ đang mở
    CHECK_THROWS(reg.addRestored(motorbike(9, "T-8", "59X1-77777", at(16, 8))), DomainError);   // trùng biển đang mở
    CHECK_THROWS(reg.addRestored(nullptr), DomainError);

    // Lượt đã đóng được khôi phục: không chiếm chỉ mục mở
    auto closed = motorbike(3, "T-3", "59X1-33333", at(15, 8));
    closed->restoreClosed(closed->quoteAt(at(15, 9), ExitReason::Normal));
    reg.addRestored(std::move(closed));
    CHECK(!reg.isOpen(3));
    CHECK(reg.findOpenByCard(CardKind::Ticket, "T-3") == nullptr);
    CHECK_EQ(reg.nextId(), SessionId(8));  // id nhỏ hơn không kéo lùi nextId
}

// ---------- YC1: OvernightScanner ----------

TEST_CASE(scanner_chi_liet_ke_luot_mo_qua_dem) {
    SessionRegistry reg;
    OvernightScanner scanner(reg);
    CHECK(scanner.scan(at(16, 23)).empty());  // sổ rỗng

    reg.addOpen(motorbike(1, "T-1", "59X1-11111", at(16, 8)));    // qua đêm
    reg.addOpen(motorbike(2, "T-2", "59X1-22222", at(17, 8)));    // vào hôm sau, chưa qua đêm
    reg.addOpen(std::make_unique<ParkingSession>(
        makeSession(3, VehicleType::Bicycle, ZoneType::Bicycle, CardKind::Ticket, "T-3", std::nullopt, at(15, 8))));

    auto items = scanner.scan(at(17, 9));
    CHECK_EQ(items.size(), std::size_t(2));  // lượt 1 (1 đêm) và lượt 3 (2 đêm)
    bool saw1 = false, saw3 = false;
    for (const auto& it : items) {
        if (it.sessionId == 1) { saw1 = true; CHECK_EQ(it.nights, 1); CHECK(it.plate.has_value()); }
        if (it.sessionId == 3) { saw3 = true; CHECK_EQ(it.nights, 2); CHECK(!it.plate.has_value()); }
        CHECK(it.sessionId != 2);
    }
    CHECK(saw1);
    CHECK(saw3);
}

TEST_CASE(scanner_bo_qua_luot_da_dong) {
    SessionRegistry reg;
    OvernightScanner scanner(reg);
    reg.addOpen(motorbike(1, "T-1", "59X1-11111", at(16, 8)));
    CHECK_EQ(scanner.scan(at(17, 9)).size(), std::size_t(1));
    reg.close(1, reg.findById(1)->quoteAt(at(16, 18), ExitReason::Normal));
    CHECK(scanner.scan(at(17, 9)).empty());
}

TEST_CASE(scanner_bien_moc_22h) {
    SessionRegistry reg;
    OvernightScanner scanner(reg);
    reg.addOpen(motorbike(1, "T-1", "59X1-11111", at(16, 21, 55)));
    CHECK(scanner.scan(at(16, 22, 0, 0)).empty());          // mốc == giờ quét: chưa tính
    CHECK_EQ(scanner.scan(at(16, 22, 0, 1)).size(), std::size_t(1));
}

// ---------- ParkingLot (phần Huy) ----------

TEST_CASE(lot_doi_bieu_phi_luot_dang_gui_giu_ban_cu) {
    fake::FakeClock clock(at(16, 8));
    fake::InMemoryStorage storage;
    fake::RecordingNotifier notifier;
    ParkingLot lot(clock, storage, notifier);

    const SessionId before = lot.enterVehicle(VehicleType::Motorbike, "59X1-11111").id();
    CHECK_EQ(lot.currentFeeSchedule().version(), 1);

    FeeScheduleSpec next;
    next.motorbikeFee = Money(9000);
    lot.updateFeeSchedule(next);
    CHECK_EQ(lot.currentFeeSchedule().version(), 2);  // số phiên bản tự tăng, bỏ qua version trong spec

    const SessionId after = lot.enterVehicle(VehicleType::Motorbike, "59X1-22222").id();
    clock.setNow(at(16, 17));
    CHECK_EQ(lot.currentFee(before).vnd(), 4000);  // giữ biểu phí lúc vào
    CHECK_EQ(lot.currentFee(after).vnd(), 9000);   // lượt mới dùng biểu phí mới
}

TEST_CASE(lot_quet_qua_dem_va_phi_hien_tai) {
    fake::FakeClock clock(at(16, 8));
    fake::InMemoryStorage storage;
    fake::RecordingNotifier notifier;
    ParkingLot lot(clock, storage, notifier);

    const SessionId id = lot.enterVehicle(VehicleType::Car, "51A-12345").id();
    CHECK(lot.scanOvernight().empty());
    CHECK_EQ(lot.currentFee(id).vnd(), 20000);

    clock.setNow(at(17, 9));
    auto items = lot.scanOvernight();
    CHECK_EQ(items.size(), std::size_t(1));
    CHECK_EQ(items[0].nights, 1);
    CHECK_EQ(lot.currentFee(id).vnd(), 20000 + 50000);
    CHECK_EQ(lot.openSessions().size(), std::size_t(1));

    CHECK_THROWS(lot.currentFee(999), DomainError);  // không có lượt
}

int test_huy_pricing_session() {
    RUN_TEST(ticket_policy_theo_loai_xe);
    RUN_TEST(ticket_policy_dung_bieu_phi_trong_ngu_canh);
    RUN_TEST(monthly_policy_mien_phi_khi_the_con_hieu_luc);
    RUN_TEST(monthly_policy_tinh_phi_luot_khi_het_han_hoac_bi_khoa);
    RUN_TEST(session_hop_le_va_trang_thai_ban_dau);
    RUN_TEST(session_vi_pham_cam_ket_bi_chan);
    RUN_TEST(session_xe_may_duoc_dieu_tiet_sang_khu_o_to);
    RUN_TEST(session_bao_gia_trong_ngay_va_qua_dem);
    RUN_TEST(session_mat_the_luot_bi_phat);
    RUN_TEST(session_mat_the_luot_khong_ap_dung_cho_the_thang);
    RUN_TEST(session_thoi_diem_khong_hop_le);
    RUN_TEST(session_dong_mot_chieu_va_bat_bien);
    RUN_TEST(registry_them_va_tra_cuu);
    RUN_TEST(registry_chan_vi_pham_va_khong_doi_trang_thai);
    RUN_TEST(registry_dong_luot_giai_phong_the_va_bien_so);
    RUN_TEST(registry_khoi_phuc_cap_nhat_nextid);
    RUN_TEST(scanner_chi_liet_ke_luot_mo_qua_dem);
    RUN_TEST(scanner_bo_qua_luot_da_dong);
    RUN_TEST(scanner_bien_moc_22h);
    RUN_TEST(lot_doi_bieu_phi_luot_dang_gui_giu_ban_cu);
    RUN_TEST(lot_quet_qua_dem_va_phi_hien_tai);
    return 0;
}
