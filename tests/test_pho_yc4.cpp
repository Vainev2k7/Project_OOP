// YC4 (Pho): Zone + ZoneOccupancyMonitor + INotifier (ca #1 Zone, #14 chống lặp & cô lập lỗi).
#include "TestHarness.h"
#include "domain/value/DateTimeEpoch.h"
#include "domain/common/DomainError.h"
#include "domain/entity/Zone.h"
#include "domain/service/ZoneOccupancyMonitor.h"
#include "fakes/FailingNotifier.h"
#include "fakes/RecordingNotifier.h"

using namespace parking;

TEST_CASE(zone_constructor_vi_pham_cam_ket) {
    CHECK_THROWS(Zone(ZoneKind::Motorbike, 0, 1), DomainError);    // sức chứa 0
    CHECK_THROWS(Zone(ZoneKind::Motorbike, 10, 0), DomainError);   // ngưỡng 0
    CHECK_THROWS(Zone(ZoneKind::Motorbike, 10, 10), DomainError);  // ngưỡng = sức chứa
    CHECK_THROWS(Zone(ZoneKind::Motorbike, 10, 3, 11), DomainError);  // đang đỗ > sức chứa
    CHECK_THROWS(Zone(ZoneKind::Motorbike, 10, 3, -1), DomainError);
    CHECK_NOTHROW(Zone(ZoneKind::Motorbike, 10, 3, 10));  // biên hợp lệ: đầy
}

TEST_CASE(zone_occupy_release_bien) {
    Zone z(ZoneKind::Car, 2, 1);
    CHECK_THROWS(z.release(), DomainError);  // rỗng
    z.occupy();
    z.occupy();
    CHECK_EQ(z.occupied(), 2);
    CHECK_EQ(z.available(), 0);
    CHECK_THROWS(z.occupy(), DomainError);  // đầy
    CHECK_EQ(z.occupied(), 2);              // không đổi sau khi ném
    z.release();
    CHECK_EQ(z.occupied(), 1);
}

TEST_CASE(zone_level) {
    Zone z(ZoneKind::Motorbike, 10, 3);
    CHECK(z.level() == OccupancyLevel::Normal);
    for (int i = 0; i < 6; ++i) z.occupy();  // còn 4 chỗ
    CHECK(z.level() == OccupancyLevel::Normal);
    z.occupy();  // còn 3 chỗ
    CHECK(z.level() == OccupancyLevel::NearFull);
    for (int i = 0; i < 3; ++i) z.occupy();  // còn 0
    CHECK(z.level() == OccupancyLevel::Full);
}

TEST_CASE(zone_doi_suc_chua_va_nguong) {
    Zone z(ZoneKind::Motorbike, 10, 3, 5);
    CHECK_THROWS(z.changeCapacity(4), DomainError);   // < occupied
    CHECK_THROWS(z.changeCapacity(3), DomainError);   // <= ngưỡng (và < occupied)
    CHECK_THROWS(z.changeThreshold(10), DomainError); // >= sức chứa
    CHECK_THROWS(z.changeThreshold(0), DomainError);
    CHECK_THROWS(z.reconfigure(5, 5), DomainError);   // ngưỡng >= sức chứa
    CHECK_EQ(z.capacity(), 10);                       // không đổi sau mọi lần ném
    CHECK_EQ(z.nearFullThreshold(), 3);
    CHECK_NOTHROW(z.changeCapacity(5));               // đúng bằng occupied: hợp lệ
    CHECK_EQ(z.capacity(), 5);
    CHECK_NOTHROW(z.reconfigure(8, 2));
    CHECK_EQ(z.capacity(), 8);
    CHECK_EQ(z.nearFullThreshold(), 2);
}

TEST_CASE(monitor_dung_ba_canh_bao_khong_lap) {
    // Khu 10 chỗ, ngưỡng 3 chỗ trống.
    fake::RecordingNotifier notifier;
    ZoneOccupancyMonitor monitor(notifier);
    Zone z(ZoneKind::Motorbike, 10, 3);
    const DateTime t = fromEpoch(100);

    for (int i = 0; i < 6; ++i) { z.occupy(); monitor.observe(z, t); }
    CHECK_EQ(notifier.alerts.size(), std::size_t(0));  // còn 4 chỗ: bình thường

    z.occupy(); monitor.observe(z, t);                 // còn 3: Sắp đầy (cảnh báo 1)
    CHECK_EQ(notifier.alerts.size(), std::size_t(1));
    CHECK(notifier.alerts[0].newLevel() == OccupancyLevel::NearFull);

    // Vào/ra quanh biên 3-4 chỗ trống không được báo lặp quá số lần đổi mức thật.
    z.occupy(); monitor.observe(z, t);                 // còn 2: vẫn NearFull -> không báo
    z.release(); monitor.observe(z, t);                // còn 3: vẫn NearFull -> không báo
    CHECK_EQ(notifier.alerts.size(), std::size_t(1));

    z.occupy(); z.occupy(); z.occupy(); monitor.observe(z, t);  // còn 0: Đã đầy (cảnh báo 2)
    CHECK_EQ(notifier.alerts.size(), std::size_t(2));
    CHECK(notifier.alerts[1].newLevel() == OccupancyLevel::Full);
    CHECK_EQ(notifier.alerts[1].occupied(), 10);

    z.release(); monitor.observe(z, t);                // còn 1: Full -> NearFull (cảnh báo 3)
    CHECK_EQ(notifier.alerts.size(), std::size_t(3));
    CHECK(notifier.alerts[2].prevLevel() == OccupancyLevel::Full);
    CHECK(notifier.alerts[2].newLevel() == OccupancyLevel::NearFull);

    monitor.observe(z, t);                             // quan sát lại cùng mức: không báo
    CHECK_EQ(notifier.alerts.size(), std::size_t(3));
}

TEST_CASE(monitor_ba_khu_doc_lap) {
    fake::RecordingNotifier notifier;
    ZoneOccupancyMonitor monitor(notifier);
    Zone bike(ZoneKind::Bicycle, 4, 1), car(ZoneKind::Car, 4, 1);
    for (int i = 0; i < 4; ++i) { bike.occupy(); monitor.observe(bike, fromEpoch(1)); }
    CHECK(monitor.lastLevel(ZoneKind::Bicycle) == OccupancyLevel::Full);
    CHECK(monitor.lastLevel(ZoneKind::Car) == OccupancyLevel::Normal);  // khu khác không bị ảnh hưởng
    monitor.observe(car, fromEpoch(1));
    for (const OccupancyAlert& a : notifier.alerts) CHECK(a.zone() == ZoneKind::Bicycle);
}

TEST_CASE(monitor_co_lap_loi_notifier) {
    fake::FailingNotifier notifier;
    ZoneOccupancyMonitor monitor(notifier);
    Zone z(ZoneKind::Car, 3, 1);
    z.occupy(); z.occupy();  // còn 1 chỗ: NearFull
    CHECK_NOTHROW(monitor.observe(z, fromEpoch(5)));  // lỗi kênh KHÔNG lan ra
    CHECK_EQ(notifier.calls, 1);
    CHECK_EQ(monitor.notifyFailures(), 1);
    CHECK(monitor.lastLevel(ZoneKind::Car) == OccupancyLevel::NearFull);  // mức vẫn được cập nhật
    CHECK_NOTHROW(monitor.observe(z, fromEpoch(6)));
    CHECK_EQ(notifier.calls, 1);  // không thử báo lại cùng mức
    z.occupy();                   // nghiệp vụ vẫn chạy bình thường
    CHECK_EQ(z.occupied(), 3);
}

TEST_CASE(monitor_syncFrom_khong_bao_gia) {
    fake::RecordingNotifier notifier;
    ZoneOccupancyMonitor monitor(notifier);
    Zone z(ZoneKind::Motorbike, 10, 3, 9);  // vừa nạp từ snapshot: đang NearFull
    monitor.syncFrom(z);
    monitor.observe(z, fromEpoch(1));
    CHECK(notifier.alerts.empty());
}

TEST_CASE(occupancy_alert_bat_bien) {
    CHECK_THROWS(OccupancyAlert(ZoneKind::Car, OccupancyLevel::Full, OccupancyLevel::Full, 3, 3, fromEpoch(0)),
                 DomainError);
    CHECK_THROWS(OccupancyAlert(ZoneKind::Car, OccupancyLevel::Normal, OccupancyLevel::Full, 4, 3, fromEpoch(0)),
                 DomainError);
    CHECK_THROWS(OccupancyAlert(ZoneKind::Car, OccupancyLevel::Normal, OccupancyLevel::Full, 1, 0, fromEpoch(0)),
                 DomainError);
    OccupancyAlert a(ZoneKind::Car, OccupancyLevel::Normal, OccupancyLevel::Full, 3, 3, fromEpoch(7));
    OccupancyAlert b(ZoneKind::Car, OccupancyLevel::Normal, OccupancyLevel::Full, 3, 3, fromEpoch(7));
    CHECK(a == b);
    CHECK(!a.describe().empty());
}

int test_pho_yc4() {
    RUN_TEST(zone_constructor_vi_pham_cam_ket);
    RUN_TEST(zone_occupy_release_bien);
    RUN_TEST(zone_level);
    RUN_TEST(zone_doi_suc_chua_va_nguong);
    RUN_TEST(monitor_dung_ba_canh_bao_khong_lap);
    RUN_TEST(monitor_ba_khu_doc_lap);
    RUN_TEST(monitor_co_lap_loi_notifier);
    RUN_TEST(monitor_syncFrom_khong_bao_gia);
    RUN_TEST(occupancy_alert_bat_bien);
    return 0;
}
