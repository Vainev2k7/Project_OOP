// Test khói: chứng minh Domain chạy được chỉ với fake (không cần hạ tầng thật).
// Mỗi thành viên tạo tệp riêng: tests/test_<tên>_<chủ đề>.cpp (có hàm test_xxx()).
#include "TestHarness.h"
#include "domain/ParkingLot.h"
#include "domain/common/DomainError.h"
#include "fakes/FakeClock.h"
#include "fakes/InMemoryStorage.h"
#include "fakes/RecordingNotifier.h"

TEST_CASE(domain_chay_voi_fake) {
    parking::fake::FakeClock clock(parking::DateTime(1000));
    parking::fake::InMemoryStorage storage;
    parking::fake::RecordingNotifier notifier;
    parking::ParkingLot lot(clock, storage, notifier);

    CHECK_EQ(lot.now(), parking::DateTime(1000));
    clock.advanceSeconds(60);
    CHECK_EQ(lot.now(), parking::DateTime(1060));
}

TEST_CASE(fake_storage_gia_lap_loi_ghi) {
    parking::fake::InMemoryStorage storage;
    storage.failNextWrite = true;
    CHECK_THROWS(storage.saveSnapshot("x"), std::runtime_error);
    CHECK_NOTHROW(storage.saveSnapshot("x"));  // chỉ hỏng đúng 1 lần
}

int test_smoke() {
    RUN_TEST(domain_chay_voi_fake);
    RUN_TEST(fake_storage_gia_lap_loi_ghi);
    return 0;
}
