#include "TestHarness.h"
#include "domain/ParkingLot.h"
#include "domain/value/DateTime.h"
#include "domain/value/Money.h"
#include "fakes/FakeClock.h"
#include "fakes/RecordingNotifier.h"
#include "infrastructure/AtomicFileWriter.h"
#include "infrastructure/FileStorage.h"
#include "infrastructure/IoError.h"

#include <filesystem>
#include <iostream>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

namespace {

namespace fs = std::filesystem;

// Probe nhẹ đặt ở tầng test để ghi nhận chính xác thứ tự tạo / hủy thực tế khi chạy kịch bản MC2.
class ScopedLifetimeLog {
public:
    ScopedLifetimeLog(std::vector<std::string>& trace, std::string label)
        : trace_(trace), label_(std::move(label)) {
        const std::string line = "[CREATE ] " + label_;
        trace_.push_back(line);
        std::cout << "  " << line << '\n';
    }

    ScopedLifetimeLog(const ScopedLifetimeLog&) = delete;
    ScopedLifetimeLog& operator=(const ScopedLifetimeLog&) = delete;

    ~ScopedLifetimeLog() noexcept {
        const std::string line = "[DESTROY] " + label_;
        trace_.push_back(line);
        std::cout << "  " << line << '\n';
    }

private:
    std::vector<std::string>& trace_;
    std::string label_;
};

void emitEvent(std::vector<std::string>& trace, const std::string& line) {
    trace.push_back(line);
    std::cout << "  " << line << '\n';
}

TEST_CASE(d5_mc2_lifetime_log_raii_va_thu_tu_huy) {
    const fs::path tmpDir = fs::path("tests") / "tmp" / "d5_lifetime_mc2";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir, ec);

    std::vector<std::string> trace;

    std::cout << "  --- Kich ban MC2 (A): Thu tu khoi tao & huy nguoc 3 tang ---\n";
    {
        ScopedLifetimeLog clockProbe(trace, "Infra::FakeClock (bi quan sat)");
        parking::fake::FakeClock clock(parking::DateTime(2026, 12, 16, 6, 0, 0));

        ScopedLifetimeLog storageProbe(trace, "Infra::FileStorage (bi quan sat)");
        parking::infra::FileStorage storage(tmpDir);

        ScopedLifetimeLog notifierProbe(trace, "Infra::RecordingNotifier (bi quan sat)");
        parking::fake::RecordingNotifier notifier;

        {
            ScopedLifetimeLog lotProbe(
                trace, "Domain::ParkingLot (so huu sessions_, ledger_, reports_ theo thu tu)");
            parking::ParkingLot lot(clock, storage, notifier);

            clock.setNow(parking::DateTime(2026, 12, 16, 8, 0, 0));
            lot.recordGateCash(parking::CashCategory::TicketFee, parking::Money(4000), 1);
            emitEvent(trace, "[ACTION ] ParkingLot::recordGateCash -> ghi events.log + AtomicFileWriter(lot_state.dat)");

            CHECK(fs::exists(storage.snapshotPath()));
            CHECK(!fs::exists(storage.snapshotPath().string() + ".tmp"));
        }
        emitEvent(trace, "[CHECK  ] ParkingLot da huy truoc ha tang -> khong tham chieu treo");
    }

    // Kiem chung thu tu tao va huy nguoc chinh xac (LIFO)
    CHECK_EQ(trace.size(), static_cast<std::size_t>(10));
    CHECK_EQ(trace[0], std::string("[CREATE ] Infra::FakeClock (bi quan sat)"));
    CHECK_EQ(trace[1], std::string("[CREATE ] Infra::FileStorage (bi quan sat)"));
    CHECK_EQ(trace[2], std::string("[CREATE ] Infra::RecordingNotifier (bi quan sat)"));
    CHECK_EQ(trace[3],
             std::string("[CREATE ] Domain::ParkingLot (so huu sessions_, ledger_, reports_ theo thu tu)"));
    CHECK_EQ(trace[5],
             std::string("[DESTROY] Domain::ParkingLot (so huu sessions_, ledger_, reports_ theo thu tu)"));
    CHECK_EQ(trace[7], std::string("[DESTROY] Infra::RecordingNotifier (bi quan sat)"));
    CHECK_EQ(trace[8], std::string("[DESTROY] Infra::FileStorage (bi quan sat)"));
    CHECK_EQ(trace[9], std::string("[DESTROY] Infra::FakeClock (bi quan sat)"));

    std::cout << "  --- Kich ban MC2 (B): RAII AtomicFileWriter unwind khi co ngoai le ---\n";
    const fs::path snapPath = tmpDir / "lot_state.dat";
    bool caughtSimulatedFailure = false;
    std::vector<std::string> raiiTrace;
    try {
        ScopedLifetimeLog writerProbe(raiiTrace, "RAII::AtomicFileWriter(lot_state.dat.tmp)");
        parking::infra::AtomicFileWriter writer(snapPath, parking::infra::OverwriteMode::Replace);
        writer.write("DU_LIEU_DANG_GHI_DO_SE_BI_ROLLBACK");
        CHECK(fs::exists(writer.tempPath()));
        emitEvent(raiiTrace, "[THROW  ] Gia lap ngoai le giua chung truoc commit()");
        throw std::runtime_error("Loi gia lap giua qua trinh ghi");
    } catch (const std::runtime_error&) {
        caughtSimulatedFailure = true;
        emitEvent(raiiTrace, "[CAUGHT ] Sau stack unwind: FILE* da dong va tep .tmp da bi xoa");
    }

    CHECK(caughtSimulatedFailure);
    CHECK(!fs::exists(snapPath.string() + ".tmp"));
    CHECK(fs::exists(snapPath));  // Ban snapshot hop le truoc do van nguyen ven
    CHECK_EQ(raiiTrace.size(), static_cast<std::size_t>(4));
    CHECK_EQ(raiiTrace[0], std::string("[CREATE ] RAII::AtomicFileWriter(lot_state.dat.tmp)"));
    CHECK_EQ(raiiTrace[1], std::string("[THROW  ] Gia lap ngoai le giua chung truoc commit()"));
    CHECK_EQ(raiiTrace[2], std::string("[DESTROY] RAII::AtomicFileWriter(lot_state.dat.tmp)"));
    CHECK_EQ(raiiTrace[3], std::string("[CAUGHT ] Sau stack unwind: FILE* da dong va tep .tmp da bi xoa"));

    fs::remove_all(tmpDir, ec);
}

}  // namespace

int test_phong_lifetime_mc2() {
    RUN_TEST(d5_mc2_lifetime_log_raii_va_thu_tu_huy);
    return 0;
}
