// Luồng ghép cả 4 phần: 15 trường hợp biên D3 §9 (mốc 22:00 theo README: entry <= 22:00:00, đếm đêm entry <= M < exit).
#include <string>

#include "TestHarness.h"
#include "domain/ParkingLot.h"
#include "domain/common/DomainError.h"
#include "fakes/FailingNotifier.h"
#include "fakes/FakeClock.h"
#include "fakes/InMemoryStorage.h"
#include "fakes/MemoryReportExporter.h"
#include "fakes/RecordingNotifier.h"
#include "infrastructure/IoError.h"

using namespace parking;
using parking::fake::FakeClock;
using parking::fake::InMemoryStorage;
using parking::fake::RecordingNotifier;

namespace {

DateTime at(int day, int h, int m = 0, int s = 0) { return DateTime(2026, 12, day, h, m, s); }

struct Env {
    FakeClock clock{at(16, 8)};
    InMemoryStorage storage;
    RecordingNotifier notifier;
    ParkingLot lot{clock, storage, notifier};
    void go(const DateTime& t) { clock.setNow(t); }
    long long revenue() const {
        long long sum = 0;
        for (const CashEntry& c : lot.cashLedger().allEntries()) sum += c.amount().vnd();
        return sum;
    }
    // Ra bình thường bằng thẻ lượt; trả tổng tiền.
    long long leave(const std::string& card, const std::string& plate) {
        const ExitQuote q = lot.quoteNormalExit(CardKind::Ticket, card, plate);
        lot.confirmExit(q);
        return q.total().vnd();
    }
};

const char* kPlate = "59X1-12345";

}  // namespace

TEST_CASE(flow_gio_dong_cong) {
    Env e;
    e.go(at(16, 22, 0, 0));
    CHECK_NOTHROW(e.lot.enterVehicle(VehicleType::Motorbike, kPlate));
    e.go(at(16, 22, 0, 1));
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Motorbike, "59X1-22222"), DomainError);
    CHECK_EQ(e.lot.zone(ZoneKind::Motorbike).occupied(), 1);
}

TEST_CASE(flow_phi_qua_dem_va_ra_soat) {
    Env e;
    e.go(at(16, 21, 55));
    const std::string card = e.lot.enterVehicle(VehicleType::Motorbike, kPlate).cardCode();
    e.go(at(16, 22, 0, 0));
    CHECK(e.lot.scanOvernight().empty());
    CHECK_EQ(e.lot.quoteNormalExit(CardKind::Ticket, card, kPlate).total().vnd(), 4000LL);
    e.go(at(16, 22, 0, 1));
    CHECK_EQ(e.lot.quoteNormalExit(CardKind::Ticket, card, kPlate).total().vnd(), 54000LL);
    e.go(at(19, 8));
    CHECK_EQ(e.lot.scanOvernight().size(), std::size_t(1));
    CHECK_EQ(e.lot.scanOvernight()[0].nights, 3);
    CHECK_EQ(e.leave(card, kPlate), 154000LL);
    CHECK_EQ(e.revenue(), 154000LL);
    CHECK(e.lot.scanOvernight().empty());
}

TEST_CASE(flow_the_thang_het_han_khi_dang_gui) {
    Env e;
    e.go(at(1, 8));
    const std::string pass = e.lot.registerMonthlyPass(kPlate).code();  // hết hạn 30/12 23:59:59
    e.go(at(30, 21));
    e.lot.enterVehicle(VehicleType::Motorbike, kPlate, pass);
    e.go(at(31, 8));
    CHECK_EQ(e.lot.quoteNormalExit(CardKind::MonthlyPass, pass, kPlate).total().vnd(), 54000LL);
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Motorbike, "59X1-99999", pass), DomainError);
}

TEST_CASE(flow_doi_bieu_phi_giua_ngay) {
    Env e;
    const std::string a = e.lot.enterVehicle(VehicleType::Motorbike, kPlate).cardCode();
    FeeScheduleSpec spec;
    spec.motorbikeFee = Money(6000);
    e.lot.updateFeeSchedule(spec);
    CHECK_EQ(e.lot.currentFeeSchedule().version(), 2);
    const std::string b = e.lot.enterVehicle(VehicleType::Motorbike, "59X1-22222").cardCode();
    CHECK_EQ(e.leave(a, kPlate), 4000LL);
    CHECK_EQ(e.leave(b, "59X1-22222"), 6000LL);
}

TEST_CASE(flow_dieu_tiet_chiem_va_tra_dung_khu_o_to) {
    Env e;
    e.lot.changeZoneThreshold(ZoneKind::Motorbike, 1);
    e.lot.changeZoneCapacity(ZoneKind::Motorbike, 2);
    e.lot.enterVehicle(VehicleType::Motorbike, "59X1-11111");
    e.lot.enterVehicle(VehicleType::Motorbike, "59X1-22222");
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Motorbike, kPlate), DomainError);
    e.lot.setOverflowMotorbikeToCar(true);
    const std::string card = e.lot.enterVehicle(VehicleType::Motorbike, kPlate).cardCode();
    CHECK_EQ(e.lot.zone(ZoneKind::Car).occupied(), 1);
    CHECK_EQ(e.leave(card, kPlate), 4000LL);  // tính giá xe máy
    CHECK_EQ(e.lot.zone(ZoneKind::Car).occupied(), 0);
    CHECK_EQ(e.lot.zone(ZoneKind::Motorbike).occupied(), 2);
}

TEST_CASE(flow_nhap_trung_nhap_sai) {
    Env e;
    e.lot.enterVehicle(VehicleType::Motorbike, kPlate);
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Motorbike, kPlate), DomainError);
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Bicycle, "59X1-22222"), DomainError);  // xe đạp có biển
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Car, ""), DomainError);                // ô tô thiếu biển
    CHECK_THROWS(e.lot.quoteNormalExit(CardKind::Ticket, "TC-150", kPlate), DomainError);
    CHECK_EQ(e.lot.openSessions().size(), std::size_t(1));
}

TEST_CASE(flow_nham_bien_so) {
    Env e;
    const std::string card = e.lot.enterVehicle(VehicleType::Motorbike, kPlate).cardCode();
    CHECK_THROWS(e.lot.quoteNormalExit(CardKind::Ticket, card, "59X1-00000"), DomainError);
    const ExitQuote q = e.lot.quoteExceptionExit(ExitReason::PlateTypo, CardKind::Ticket, card, "59X1-00000");
    CHECK_EQ(q.total().vnd(), 4000LL);
    CHECK_EQ(q.penalty().vnd(), 0LL);
    CHECK_NOTHROW(e.lot.confirmExit(q));
    CHECK_THROWS(e.lot.confirmExit(q), DomainError);  // đã đóng
}

TEST_CASE(flow_mat_the_luot) {
    Env e;
    const std::string card = e.lot.enterVehicle(VehicleType::Motorbike, kPlate).cardCode();
    const ExitQuote q = e.lot.quoteExceptionExit(ExitReason::LostTicketCard, CardKind::Ticket, "", kPlate);
    CHECK_EQ(q.total().vnd(), 54000LL);
    e.lot.confirmExit(q);
    CHECK(e.lot.ticketCards().stateOf(card) == CardState::Invalidated);
    CHECK_EQ(e.revenue(), 54000LL);
    CHECK(e.lot.enterVehicle(VehicleType::Motorbike, kPlate).cardCode() != card);
}

TEST_CASE(flow_mat_the_thang_khi_xe_trong_bai) {
    Env e;
    const std::string pass = e.lot.registerMonthlyPass(kPlate).code();
    e.lot.enterVehicle(VehicleType::Motorbike, kPlate, pass);
    CHECK_THROWS(e.lot.quoteExceptionExit(ExitReason::LostMonthlyPassInLot, CardKind::MonthlyPass, pass, kPlate),
                 DomainError);  // chưa báo mất
    e.lot.reportLostMonthlyPass(pass);
    const long long paidAtOffice = e.revenue();
    CHECK_THROWS(e.lot.quoteNormalExit(CardKind::MonthlyPass, pass, kPlate), DomainError);
    const ExitQuote q =
        e.lot.quoteExceptionExit(ExitReason::LostMonthlyPassInLot, CardKind::MonthlyPass, pass, kPlate);
    CHECK_EQ(q.total().vnd(), 4000LL);  // không phạt lần hai
    e.lot.confirmExit(q);
    CHECK_EQ(e.revenue(), paidAtOffice + 4000LL);
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Motorbike, kPlate, pass), DomainError);
}

TEST_CASE(flow_ghi_loi_giua_thao_tac_khong_doi_gi) {
    Env e;
    e.storage.setFailNextWrite();
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Motorbike, kPlate), infra::IoError);
    CHECK(e.lot.openSessions().empty());
    CHECK_EQ(e.lot.zone(ZoneKind::Motorbike).occupied(), 0);
    CHECK_EQ(e.lot.ticketCards().availableCount(), e.lot.ticketCards().totalCount());

    const ParkingSession& s = e.lot.enterVehicle(VehicleType::Motorbike, kPlate);
    const ExitQuote q = e.lot.quoteNormalExit(CardKind::Ticket, s.cardCode(), kPlate);
    e.storage.setFailNextWrite();
    CHECK_THROWS(e.lot.confirmExit(q), infra::IoError);
    CHECK_EQ(e.lot.openSessions().size(), std::size_t(1));
    CHECK_EQ(e.lot.cashLedger().size(), std::size_t(0));

    e.storage.setFailNextWrite();
    CHECK_THROWS(e.lot.placeHold(s.id(), "nghi van", "bao ve"), infra::IoError);
    CHECK(e.lot.activeHolds().empty());
    e.lot.placeHold(s.id(), "nghi van", "bao ve");
    e.storage.setFailNextWrite();
    CHECK_THROWS(e.lot.liftHold(s.id(), "quan ly", "xong"), infra::IoError);
    CHECK_EQ(e.lot.activeHolds().size(), std::size_t(1));

    e.storage.setFailNextWrite();
    CHECK_THROWS(e.lot.updateFeeSchedule(FeeScheduleSpec{}), infra::IoError);
    CHECK_EQ(e.lot.currentFeeSchedule().version(), 1);
}

TEST_CASE(flow_tam_giu_chan_ca_ba_duong_ra) {
    Env e;
    const ParkingSession& t = e.lot.enterVehicle(VehicleType::Motorbike, kPlate);
    const std::string pass = e.lot.registerMonthlyPass("59X1-22222").code();
    const ParkingSession& m = e.lot.enterVehicle(VehicleType::Motorbike, "59X1-22222", pass);
    const ExitQuote before = e.lot.quoteNormalExit(CardKind::Ticket, t.cardCode(), kPlate);
    e.lot.placeHold(t.id(), "nghi van", "bao ve");
    e.lot.placeHold(m.id(), "nghi van", "bao ve");
    const long long money = e.revenue();
    CHECK_THROWS(e.lot.confirmExit(before), DomainError);  // lập lệnh giữa hai bước
    CHECK_THROWS(e.lot.quoteNormalExit(CardKind::Ticket, t.cardCode(), kPlate), DomainError);
    CHECK_THROWS(e.lot.quoteNormalExit(CardKind::MonthlyPass, pass, "59X1-22222"), DomainError);
    CHECK_THROWS(e.lot.quoteExceptionExit(ExitReason::LostTicketCard, CardKind::Ticket, "", kPlate), DomainError);
    CHECK_THROWS(e.lot.placeHold(t.id(), "lan 2", "bao ve"), DomainError);
    CHECK_EQ(e.revenue(), money);
    CHECK_EQ(e.lot.zone(ZoneKind::Motorbike).occupied(), 2);
    e.lot.liftHold(t.id(), "quan ly", "da xac minh");
    CHECK_THROWS(e.lot.liftHold(t.id(), "quan ly", "lan 2"), DomainError);
    CHECK_NOTHROW(e.leave(t.cardCode(), kPlate));
}

TEST_CASE(flow_bao_gia_cu_qua_moc_dong_cong_bi_tu_choi) {
    Env e;
    e.go(at(16, 21, 0));
    const std::string card = e.lot.enterVehicle(VehicleType::Motorbike, kPlate).cardCode();
    const ExitQuote q = e.lot.quoteNormalExit(CardKind::Ticket, card, kPlate);
    e.go(at(16, 22, 0, 1));
    CHECK_THROWS(e.lot.confirmExit(q), DomainError);
    CHECK_EQ(e.lot.openSessions().size(), std::size_t(1));
}

TEST_CASE(flow_ca_giap_ranh_tu_luong_that) {
    Env e;
    e.go(at(16, 12, 0, 0));
    parking::fake::MemoryReportExporter out;
    e.lot.exportShiftReport(ReportMode::CloseShift, out);
    e.lot.enterVehicle(VehicleType::Motorbike, kPlate);  // vào đúng 12:00:00 -> ca chiều
    e.go(at(16, 17));
    const ShiftReportData r = e.lot.previewShiftReport();
    CHECK_EQ(r.entries(), 1);
    CHECK_EQ(r.carriedOver(), 0);
    CHECK_EQ(r.remainingTotal(), 1);
}

TEST_CASE(flow_notifier_loi_khong_chan_vao_ra) {
    FakeClock c(at(16, 8));
    InMemoryStorage s;
    parking::fake::FailingNotifier bad;
    ParkingLot lot(c, s, bad);
    lot.changeZoneThreshold(ZoneKind::Car, 1);
    lot.changeZoneCapacity(ZoneKind::Car, 2);
    const std::string card = lot.enterVehicle(VehicleType::Car, "51B2-00001").cardCode();
    CHECK_NOTHROW(lot.confirmExit(lot.quoteNormalExit(CardKind::Ticket, card, "51B2-00001")));
    CHECK(bad.calls > 0);
    CHECK_EQ(lot.zone(ZoneKind::Car).occupied(), 0);
}

TEST_CASE(flow_luu_va_nap_lai_toan_bo) {
    Env a;
    const std::string pass = a.lot.registerMonthlyPass("59X1-22222").code();
    const ParkingSession& t = a.lot.enterVehicle(VehicleType::Motorbike, kPlate);
    a.lot.enterVehicle(VehicleType::Motorbike, "59X1-22222", pass);
    a.lot.enterVehicle(VehicleType::Bicycle, "");
    const std::string closed = a.lot.enterVehicle(VehicleType::Car, "51B2-00001").cardCode();
    a.leave(closed, "51B2-00001");
    a.lot.placeHold(t.id(), "ly do | co \\ ky tu", "bao ve");
    FeeScheduleSpec spec;
    spec.motorbikeFee = Money(6000);
    a.lot.updateFeeSchedule(spec);

    FakeClock c(at(16, 9));
    RecordingNotifier n;
    ParkingLot b(c, a.storage, n);
    CHECK(b.loadFromStorage());
    CHECK_EQ(b.openSessions().size(), std::size_t(3));
    CHECK_EQ(b.sessions().allSessions().size(), std::size_t(4));
    CHECK_EQ(b.activeHolds().size(), std::size_t(1));
    CHECK_EQ(b.currentFeeSchedule().version(), 2);
    CHECK_EQ(b.cashLedger().size(), a.lot.cashLedger().size());
    CHECK(n.alerts.empty());
    CHECK_THROWS(b.quoteNormalExit(CardKind::Ticket, t.cardCode(), kPlate), DomainError);  // vẫn bị giữ
    b.liftHold(t.id(), "quan ly", "xong");
    CHECK_EQ(b.quoteNormalExit(CardKind::Ticket, t.cardCode(), kPlate).total().vnd(), 4000LL);  // biểu phí lúc vào
    CHECK_EQ(b.quoteNormalExit(CardKind::MonthlyPass, pass, "59X1-22222").total().vnd(), 0LL);
    CHECK(b.loadFromStorage());  // nạp lần hai: không treo tham chiếu
    CHECK_EQ(b.openSessions().size(), std::size_t(3));
}

int test_flow() {
    RUN_TEST(flow_gio_dong_cong);
    RUN_TEST(flow_phi_qua_dem_va_ra_soat);
    RUN_TEST(flow_the_thang_het_han_khi_dang_gui);
    RUN_TEST(flow_doi_bieu_phi_giua_ngay);
    RUN_TEST(flow_dieu_tiet_chiem_va_tra_dung_khu_o_to);
    RUN_TEST(flow_nhap_trung_nhap_sai);
    RUN_TEST(flow_nham_bien_so);
    RUN_TEST(flow_mat_the_luot);
    RUN_TEST(flow_mat_the_thang_khi_xe_trong_bai);
    RUN_TEST(flow_ghi_loi_giua_thao_tac_khong_doi_gi);
    RUN_TEST(flow_tam_giu_chan_ca_ba_duong_ra);
    RUN_TEST(flow_bao_gia_cu_qua_moc_dong_cong_bi_tu_choi);
    RUN_TEST(flow_ca_giap_ranh_tu_luong_that);
    RUN_TEST(flow_notifier_loi_khong_chan_vao_ra);
    RUN_TEST(flow_luu_va_nap_lai_toan_bo);
    return 0;
}
