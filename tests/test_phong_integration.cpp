#include "TestHarness.h"
#include "domain/ParkingLot.h"
#include "domain/common/DomainError.h"
#include "domain/value/LotSnapshotData.h"
#include "fakes/FailingReportExporter.h"
#include "fakes/FakeClock.h"
#include "fakes/InMemoryStorage.h"
#include "fakes/MemoryReportExporter.h"
#include "fakes/RecordingNotifier.h"
#include "infrastructure/FileStorage.h"
#include "infrastructure/IoError.h"
#include "infrastructure/ReportExporters.h"

#include <filesystem>
#include <string>

namespace {

namespace fs = std::filesystem;

using parking::CashCategory;
using parking::DateTime;
using parking::DomainError;
using parking::LotSnapshotData;
using parking::Money;
using parking::ParkingLot;
using parking::ReportMode;
using parking::SnapshotCodec;

TEST_CASE(phong_snapshot_codec_escape_va_validate) {
    // Escaping '|' va '\' dung theo README 3.2
    const std::string raw = R"(Ly do | giu xe \ tam thoi | #1)";
    const std::string escaped = SnapshotCodec::escapeField(raw);
    CHECK(escaped.find(R"(\|)") != std::string::npos);
    CHECK(escaped.find(R"(\\)") != std::string::npos);
    CHECK_EQ(SnapshotCodec::unescapeField(escaped), raw);

    // Round-trip LotSnapshotData co ca HoldRecord chua '|' va '\'
    LotSnapshotData data;
    data.shiftStart = DateTime(2026, 12, 16, 6, 0, 0);
    data.overflowMotorbikeToCar = true;
    data.holdRecords.push_back({1, 10, raw, "baove", DateTime(2026, 12, 16, 8, 30, 0), true, "", "", DateTime()});
    data.cashRecords.push_back(
        {1, DateTime(2026, 12, 16, 9, 0, 0), CashCategory::TicketFee, Money(4000), true, 10});

    const std::string encoded = SnapshotCodec::serialize(data);
    const LotSnapshotData decoded = SnapshotCodec::deserialize(encoded);
    CHECK_EQ(decoded.shiftStart, data.shiftStart);
    CHECK_EQ(decoded.overflowMotorbikeToCar, true);
    CHECK_EQ(decoded.cashRecords.size(), static_cast<std::size_t>(1));
    CHECK_EQ(decoded.cashRecords[0], data.cashRecords[0]);
    CHECK_EQ(decoded.holdRecords.size(), static_cast<std::size_t>(1));
    CHECK_EQ(decoded.holdRecords[0].reason, raw);

    // Co tinh vi pham dinh dang -> nem DomainError
    CHECK_THROWS(SnapshotCodec::escapeField("dong1\ndong2"), DomainError);
    CHECK_THROWS(SnapshotCodec::unescapeField("abc\\"), DomainError);
    CHECK_THROWS(SnapshotCodec::unescapeField("abc\\n"), DomainError);
    CHECK_THROWS(SnapshotCodec::deserialize(""), DomainError);
    CHECK_THROWS(SnapshotCodec::deserialize("FORMAT|99\nSHIFT|1000|0\n"), DomainError);
    CHECK_THROWS(SnapshotCodec::deserialize("FORMAT|1\n"), DomainError);
    CHECK_THROWS(SnapshotCodec::deserialize("FORMAT|1\nSHIFT|1000|0\nUNKNOWN|1\n"), DomainError);
    CHECK_THROWS(
        SnapshotCodec::deserialize("FORMAT|1\nSHIFT|1000|0\nCASH|1|1000|0|-500|1|\n"),
        DomainError);
}

TEST_CASE(phong_parking_lot_cash_va_strong_guarantee) {
    parking::fake::FakeClock clock(DateTime(2026, 12, 16, 6, 0, 0));
    parking::fake::InMemoryStorage storage;
    parking::fake::RecordingNotifier notifier;
    ParkingLot lot(clock, storage, notifier);

    // 1. Khoan 0d khong tao CashEntry va khong ghi log (README 3.2)
    CHECK_NOTHROW(lot.recordGateCash(CashCategory::TicketFee, Money(0), 1));
    CHECK_EQ(lot.cashLedger().size(), static_cast<std::size_t>(0));
    CHECK_EQ(storage.events().size(), static_cast<std::size_t>(0));

    // 2. Vi pham cam ket: the thang khong duoc thu tai cong -> nem DomainError, giu nguyen so
    CHECK_THROWS(lot.recordGateCash(CashCategory::MonthlyPassRegister, Money(50000)), DomainError);
    CHECK_EQ(lot.cashLedger().size(), static_cast<std::size_t>(0));

    // 3. Tiem loi appendEvent -> nem IoError, khong thay doi ledger (Strong Guarantee)
    clock.setNow(DateTime(2026, 12, 16, 8, 0, 0));
    storage.setFailNextWrite(true);
    CHECK_THROWS(lot.recordGateCash(CashCategory::TicketFee, Money(4000), 101),
                 parking::infra::IoError);
    CHECK_EQ(lot.cashLedger().size(), static_cast<std::size_t>(0));

    // 4. Ghi thanh cong va kiem tra lastSnapshotSaveFailed khi snapshot loi
    storage.setFailNextSnapshotWrite(true);
    CHECK_NOTHROW(lot.recordGateCash(CashCategory::TicketFee, Money(4000), 101));
    CHECK_EQ(lot.cashLedger().size(), static_cast<std::size_t>(1));
    CHECK(lot.lastSnapshotSaveFailed());

    CHECK(lot.persist());
    CHECK(!lot.lastSnapshotSaveFailed());

    clock.setNow(DateTime(2026, 12, 16, 10, 0, 0));
    CHECK_NOTHROW(lot.recordPassCash(CashCategory::MonthlyPassRegister, Money(50000)));
    CHECK_EQ(lot.cashLedger().size(), static_cast<std::size_t>(2));
}

TEST_CASE(phong_parking_lot_shift_report_va_failing_exporter) {
    parking::fake::FakeClock clock(DateTime(2026, 12, 16, 6, 0, 0));
    parking::fake::InMemoryStorage storage;
    parking::fake::RecordingNotifier notifier;
    ParkingLot lot(clock, storage, notifier);

    clock.setNow(DateTime(2026, 12, 16, 9, 0, 0));
    lot.recordGateCash(CashCategory::TicketFee, Money(4000), 1);
    clock.setNow(DateTime(2026, 12, 16, 11, 0, 0));
    lot.recordPassCash(CashCategory::MonthlyPassRegister, Money(50000));

    clock.setNow(DateTime(2026, 12, 16, 12, 0, 0));
    const auto preview = lot.previewShiftReport();
    CHECK_EQ(preview.gateRevenue().vnd(), 4000LL);
    CHECK_EQ(preview.managementRevenue().vnd(), 50000LL);
    CHECK_EQ(preview.totalRevenue().vnd(), 54000LL);
    CHECK_EQ(lot.currentShiftStart(), DateTime(2026, 12, 16, 6, 0, 0));

    // Loi xuat bao cao -> khong doi moc ca
    parking::fake::FailingReportExporter failExp;
    CHECK_THROWS(lot.exportShiftReport(ReportMode::CloseShift, failExp), parking::infra::IoError);
    CHECK_EQ(lot.currentShiftStart(), DateTime(2026, 12, 16, 6, 0, 0));

    // Xuat thanh cong va chot ca
    parking::fake::MemoryReportExporter memExp;
    const auto closed = lot.exportShiftReport(ReportMode::CloseShift, memExp);
    CHECK_EQ(closed.totalRevenue().vnd(), 54000LL);
    CHECK_EQ(memExp.exported().size(), static_cast<std::size_t>(1));
    CHECK_EQ(lot.currentShiftStart(), DateTime(2026, 12, 16, 12, 0, 0));
}

TEST_CASE(phong_parking_lot_file_storage_roundtrip_va_corrupt_snapshot) {
    const fs::path tmpDir = fs::path("tests") / "tmp" / "phong_integration";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir, ec);

    parking::fake::FakeClock clock(DateTime(2026, 12, 16, 6, 0, 0));
    parking::infra::FileStorage storage(tmpDir);
    parking::fake::RecordingNotifier notifier;

    {
        ParkingLot lot1(clock, storage, notifier);
        CHECK(!lot1.loadFromStorage());  // Lan chay dau chua co tep

        clock.setNow(DateTime(2026, 12, 16, 8, 30, 0));
        lot1.recordGateCash(CashCategory::TicketFee, Money(20000), 7);
        clock.setNow(DateTime(2026, 12, 16, 10, 15, 0));
        lot1.recordPassCash(CashCategory::MonthlyPassRenew, Money(50000));

        clock.setNow(DateTime(2026, 12, 16, 12, 0, 0));
        parking::infra::CsvReportExporter csvExp(tmpDir / "ca1.csv");
        lot1.exportShiftReport(ReportMode::CloseShift, csvExp);
        CHECK(fs::exists(tmpDir / "ca1.csv"));
    }

    // Khoi phuc len doi tuong ParkingLot moi tu tep lot_state.dat that
    {
        ParkingLot lot2(clock, storage, notifier);
        CHECK(lot2.loadFromStorage());
        CHECK_EQ(lot2.currentShiftStart(), DateTime(2026, 12, 16, 12, 0, 0));
        CHECK_EQ(lot2.cashLedger().size(), static_cast<std::size_t>(2));
        CHECK_EQ(lot2.cashLedger().allEntries()[0].amount().vnd(), 20000LL);
        CHECK_EQ(lot2.cashLedger().allEntries()[1].amount().vnd(), 50000LL);

        // Tep ban chup hong -> nem DomainError nhung KHONG pha trang thai hien tai cua lot2
        storage.saveSnapshot("FORMAT|1\nSHIFT|1000|0\nCASH|1|1000|99|5000|1|\n");
        CHECK_THROWS(lot2.loadFromStorage(), DomainError);
        CHECK_EQ(lot2.currentShiftStart(), DateTime(2026, 12, 16, 12, 0, 0));
        CHECK_EQ(lot2.cashLedger().size(), static_cast<std::size_t>(2));
    }

    fs::remove_all(tmpDir, ec);
}

}  // namespace

int test_phong_integration() {
    RUN_TEST(phong_snapshot_codec_escape_va_validate);
    RUN_TEST(phong_parking_lot_cash_va_strong_guarantee);
    RUN_TEST(phong_parking_lot_shift_report_va_failing_exporter);
    RUN_TEST(phong_parking_lot_file_storage_roundtrip_va_corrupt_snapshot);
    return 0;
}
