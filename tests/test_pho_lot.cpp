// Pho: ghép thẻ tháng (MC2) và phân khu/điều tiết (YC4) vào ParkingLot + test lỗi/biên + khôi phục.
#include <string>
#include <utility>
#include <vector>

#include "TestHarness.h"
#include "domain/ParkingLot.h"
#include "domain/common/DomainError.h"
#include "domain/value/LotSnapshotData.h"
#include "fakes/FailingNotifier.h"
#include "infrastructure/IoError.h"
#include "fakes/FakeClock.h"
#include "fakes/InMemoryStorage.h"
#include "fakes/RecordingNotifier.h"

using namespace parking;
using parking::fake::FailingNotifier;
using parking::fake::FakeClock;
using parking::fake::InMemoryStorage;
using parking::fake::RecordingNotifier;

namespace {
struct Env {
    FakeClock clock{DateTime(2026, 12, 16, 8, 0, 0)};
    InMemoryStorage storage;
    RecordingNotifier notifier;
    ParkingLot lot{clock, storage, notifier};
};
}  // namespace

TEST_CASE(lot_the_thang_dang_ky_thu_tien_va_ghi_su_kien) {
    Env e;
    const MonthlyPass& p = e.lot.registerMonthlyPass("59a1-12345");
    CHECK_EQ(p.code(), std::string("MP-0001"));
    CHECK_EQ(e.lot.cashLedger().size(), std::size_t(1));
    CHECK_EQ(e.storage.events().size(), std::size_t(1));
    CHECK(e.lot.findPass("MP-0001") != nullptr);
    e.lot.renewMonthlyPass("MP-0001");
    CHECK_EQ(e.lot.cashLedger().size(), std::size_t(2));
}

TEST_CASE(lot_the_thang_loi_khong_doi_bo_nho) {
    Env e;
    e.lot.registerMonthlyPass("59A1-12345");
    CHECK_THROWS(e.lot.registerMonthlyPass("59A1-12345"), DomainError);  // trùng biển số
    CHECK_THROWS(e.lot.registerMonthlyPass("###"), DomainError);         // biển sai định dạng
    CHECK_THROWS(e.lot.renewMonthlyPass("MP-9999"), DomainError);        // không có thẻ
    CHECK_THROWS(e.lot.reportLostMonthlyPass("MP-9999"), DomainError);
    CHECK_EQ(e.lot.cashLedger().size(), std::size_t(1));
    CHECK_EQ(e.lot.passes().size(), std::size_t(1));

    e.storage.setFailNextWrite();
    CHECK_THROWS(e.lot.registerMonthlyPass("59A1-99999"), infra::IoError);  // ghi tệp lỗi -> không đổi gì
    CHECK_EQ(e.lot.passes().size(), std::size_t(1));
    CHECK_EQ(e.lot.cashLedger().size(), std::size_t(1));
    e.lot.registerMonthlyPass("59A1-99999");  // thử lại thành công, mã không bị nhảy
    CHECK(e.lot.findPass("MP-0002") != nullptr);
}

TEST_CASE(lot_bao_mat_the_thu_phi_va_khoa_the_cu) {
    Env e;
    e.lot.registerMonthlyPass("59A1-12345");
    const MonthlyPass& fresh = e.lot.reportLostMonthlyPass("MP-0001");
    CHECK(fresh.code() != std::string("MP-0001"));
    CHECK(!e.lot.findPass("MP-0001")->isActive());
    CHECK_THROWS(e.lot.renewMonthlyPass("MP-0001"), DomainError);  // thẻ đã khóa
    CHECK_EQ(e.lot.cashLedger().size(), std::size_t(2));
}

TEST_CASE(lot_phan_khu_chon_khu_va_dieu_tiet) {
    Env e;
    e.lot.changeZoneThreshold(ZoneKind::Motorbike, 1);  // ngưỡng phải < sức chứa nên hạ ngưỡng trước
    e.lot.changeZoneCapacity(ZoneKind::Motorbike, 2);
    CHECK_THROWS(e.lot.changeZoneCapacity(ZoneKind::Motorbike, 1), DomainError);  // sức chứa <= ngưỡng
    e.lot.enterVehicle(VehicleType::Motorbike, "59A1-11111");
    e.lot.enterVehicle(VehicleType::Motorbike, "59A1-22222");
    CHECK_THROWS(e.lot.chooseZone(VehicleType::Motorbike), DomainError);  // đầy, chưa bật điều tiết
    e.lot.setOverflowMotorbikeToCar(true);
    CHECK(e.lot.chooseZone(VehicleType::Motorbike) == ZoneKind::Car);
    CHECK(e.lot.chooseZone(VehicleType::Bicycle) == ZoneKind::Bicycle);
    e.lot.setOverflowMotorbikeToCar(false);
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Motorbike, "59A1-33333"), DomainError);  // đầy
}

TEST_CASE(lot_phan_khu_gia_tri_sai_va_loi_ghi_tep) {
    Env e;
    CHECK_THROWS(e.lot.changeZoneCapacity(ZoneKind::Car, 0), DomainError);
    CHECK_THROWS(e.lot.changeZoneCapacity(ZoneKind::Car, -3), DomainError);
    CHECK_THROWS(e.lot.changeZoneThreshold(ZoneKind::Car, -1), DomainError);
    e.lot.enterVehicle(VehicleType::Car, "51B2-00001");
    CHECK_THROWS(e.lot.changeZoneCapacity(ZoneKind::Car, 0), DomainError);

    const int before = e.lot.zone(ZoneKind::Car).capacity();
    e.storage.setFailNextWrite();
    CHECK_THROWS(e.lot.changeZoneCapacity(ZoneKind::Car, 10), infra::IoError);
    CHECK_EQ(e.lot.zone(ZoneKind::Car).capacity(), before);  // hoàn tác
    e.storage.setFailNextWrite();
    CHECK_THROWS(e.lot.enterVehicle(VehicleType::Car, "51B2-00002"), infra::IoError);
    CHECK_EQ(e.lot.zone(ZoneKind::Car).occupied(), 1);
}

TEST_CASE(lot_canh_bao_day_va_notifier_loi_khong_chan) {
    Env e;
    e.lot.changeZoneThreshold(ZoneKind::Car, 1);
    e.lot.changeZoneCapacity(ZoneKind::Car, 2);
    e.lot.enterVehicle(VehicleType::Car, "51B2-00001");  // còn 1 -> Sắp đầy
    CHECK(!e.notifier.alerts.empty());

    FakeClock c(DateTime(2026, 12, 16, 8, 0, 0));
    InMemoryStorage s;
    FailingNotifier bad;
    ParkingLot lot(c, s, bad);
    lot.changeZoneThreshold(ZoneKind::Car, 1);
    lot.changeZoneCapacity(ZoneKind::Car, 2);
    CHECK_NOTHROW(lot.enterVehicle(VehicleType::Car, "51B2-00001"));  // notifier ném vẫn không chặn nghiệp vụ
    CHECK_EQ(lot.zone(ZoneKind::Car).occupied(), 1);
    CHECK(bad.calls > 0);
}

TEST_CASE(lot_snapshot_khoi_phuc_khu_the_thang_dieu_tiet) {
    Env a;
    a.lot.registerMonthlyPass("59A1-12345");
    a.lot.reportLostMonthlyPass("MP-0001");
    a.lot.changeZoneCapacity(ZoneKind::Motorbike, 7);
    a.lot.enterVehicle(VehicleType::Motorbike, "59A1-77777");
    a.lot.setOverflowMotorbikeToCar(true);
    CHECK(a.lot.persist());

    FakeClock c(DateTime(2026, 12, 16, 9, 0, 0));
    RecordingNotifier n;
    ParkingLot b(c, a.storage, n);
    CHECK(b.loadFromStorage());
    CHECK_EQ(b.zone(ZoneKind::Motorbike).capacity(), 7);
    CHECK_EQ(b.zone(ZoneKind::Motorbike).occupied(), 1);
    CHECK(b.overflowEnabled());
    CHECK_EQ(b.passes().size(), std::size_t(2));
    CHECK(!b.findPass("MP-0001")->isActive());
    CHECK(n.alerts.empty());  // nạp lại không báo giả
    b.registerMonthlyPass("51B2-00001");
    CHECK(b.findPass("MP-0003") != nullptr);  // bộ đếm mã tiếp nối
}

TEST_CASE(codec_zone_card_pass_vong_tron_va_dong_hong) {
    LotSnapshotData d;
    d.zoneRecords.push_back(ZoneRecord{ZoneType::Car, 10, 3, 2});
    d.ticketCardRecords.push_back(TicketCardRecord{"TC-001", CardState::Invalidated});
    d.passRecords.push_back(PassRecord{"MP-0001", "59A1-12345", DateTime(100), DateTime(200), false});
    const LotSnapshotData r = SnapshotCodec::deserialize(SnapshotCodec::serialize(d));
    CHECK_EQ(r.zoneRecords.size(), std::size_t(1));
    CHECK_EQ(r.zoneRecords[0].occupied, 3);
    CHECK(r.ticketCardRecords[0].state == CardState::Invalidated);
    CHECK(!r.passRecords[0].active);

    const std::string base = SnapshotCodec::serialize(LotSnapshotData());
    CHECK_THROWS(SnapshotCodec::deserialize(base + "ZONE|2|10\n"), DomainError);
    CHECK_THROWS(SnapshotCodec::deserialize(base + "ZONE|x|10|1|1\n"), DomainError);
    CHECK_THROWS(SnapshotCodec::deserialize(base + "CARD|TC-001|9\n"), DomainError);
    CHECK_THROWS(SnapshotCodec::deserialize(base + "PASS|MP-0001|59A1-12345|1|2\n"), DomainError);
}

TEST_CASE(lot_nap_ban_chup_hong_khong_doi_trang_thai) {
    Env a;
    a.lot.enterVehicle(VehicleType::Car, "51B2-00001");
    LotSnapshotData d;
    d.zoneRecords.push_back(ZoneRecord{ZoneType::Car, 2, 5, 1});  // occupied > capacity
    a.storage.saveSnapshot(SnapshotCodec::serialize(d));
    CHECK_THROWS(a.lot.loadFromStorage(), DomainError);
    CHECK_EQ(a.lot.zone(ZoneKind::Car).capacity(), 50);
    CHECK_EQ(a.lot.zone(ZoneKind::Car).occupied(), 1);
}

TEST_CASE(entity_restore_vi_pham_cam_ket) {
    Zone z(ZoneKind::Car, 5, 1);
    CHECK_THROWS(z.restoreState(5, 1, 6), DomainError);
    CHECK_THROWS(z.restoreState(0, 0, 0), DomainError);
    CHECK_EQ(z.capacity(), 5);

    TicketCardPool pool({"A", "B"});
    CHECK_THROWS(pool.restoreStates({{"A", CardState::InUse}, {"C", CardState::Available}}), DomainError);
    CHECK_THROWS(pool.restoreStates({{"A", CardState::InUse}, {"A", CardState::InUse}}), DomainError);
    CHECK_EQ(pool.availableCount(), std::size_t(2));
    pool.restoreStates({{"A", CardState::InUse}, {"B", CardState::Invalidated}});
    CHECK_EQ(pool.invalidatedCount(), std::size_t(1));

    MonthlyPassRegistry reg;
    reg.restorePass("MP-0005", "59A1-12345", DateTime(2026, 12, 1, 0, 0, 0), DateTime(2026, 12, 30, 23, 59, 59), true);
    CHECK_THROWS(reg.restorePass("MP-0005", "51B2-00001", DateTime(2026, 12, 1, 0, 0, 0), DateTime(2026, 12, 30, 23, 59, 59), true), DomainError);
    CHECK_THROWS(reg.checkRegistrable("59A1-12345", DateTime(2026, 12, 5, 0, 0, 0)), DomainError);
    CHECK_THROWS(reg.restorePass("MP-0006", "51B2-00002", DateTime(2026, 12, 1, 0, 0, 0), DateTime(2026, 12, 30, 12, 0, 0), true), DomainError);  // hạn không 23:59:59
}

int test_pho_lot() {
    RUN_TEST(lot_the_thang_dang_ky_thu_tien_va_ghi_su_kien);
    RUN_TEST(lot_the_thang_loi_khong_doi_bo_nho);
    RUN_TEST(lot_bao_mat_the_thu_phi_va_khoa_the_cu);
    RUN_TEST(lot_phan_khu_chon_khu_va_dieu_tiet);
    RUN_TEST(lot_phan_khu_gia_tri_sai_va_loi_ghi_tep);
    RUN_TEST(lot_canh_bao_day_va_notifier_loi_khong_chan);
    RUN_TEST(lot_snapshot_khoi_phuc_khu_the_thang_dieu_tiet);
    RUN_TEST(codec_zone_card_pass_vong_tron_va_dong_hong);
    RUN_TEST(lot_nap_ban_chup_hong_khong_doi_trang_thai);
    RUN_TEST(entity_restore_vi_pham_cam_ket);
    return 0;
}
