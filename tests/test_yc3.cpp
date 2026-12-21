#include "TestHarness.h"
#include "domain/common/DomainError.h"
#include "domain/entity/CashLedger.h"
#include "domain/entity/SessionRegistry.h"
#include "domain/pricing/TicketPricingPolicy.h"
#include "domain/service/ShiftReportGenerator.h"
#include "domain/value/CashEntry.h"
#include "domain/value/DateTime.h"
#include "domain/value/Money.h"
#include "fakes/FailingReportExporter.h"
#include "fakes/MemoryReportExporter.h"
#include "infrastructure/IoError.h"
#include "infrastructure/ReportExporters.h"

#include <cstdint>
#include <filesystem>
#include <limits>
#include <memory>
#include <sstream>
#include <string>

namespace {

namespace fs = std::filesystem;

using parking::CashCategory;
using parking::CashEntry;
using parking::CashLedger;
using parking::DateTime;
using parking::DomainError;
using parking::ExitReason;
using parking::Money;
using parking::ParkingSession;
using parking::ReportMode;
using parking::SessionRegistry;
using parking::ShiftReportData;
using parking::ShiftReportGenerator;
using parking::ZoneType;

void testCashEntryAndLedger() {
    const DateTime t1(2026, 12, 16, 8, 0, 0);
    const DateTime t2(2026, 12, 16, 10, 0, 0);
    const DateTime t3(2026, 12, 16, 12, 0, 0);

    // Hop le & so sanh gia tri
    CashEntry e1(1, t1, CashCategory::TicketFee, Money{4000}, true, 101);
    CashEntry e1Copy(1, t1, CashCategory::TicketFee, Money{4000}, true, 101);
    CashEntry e2(2, t2, CashCategory::MonthlyPassRegister, Money{50000}, false, std::nullopt);
    CHECK_EQ(e1, e1Copy);
    CHECK(e1 != e2);

    // Co tinh vi pham cam ket
    CHECK_THROWS(CashEntry(0, t1, CashCategory::TicketFee, Money{4000}, true), DomainError);
    CHECK_THROWS(CashEntry(1, t1, CashCategory::TicketFee, Money{0}, true), DomainError);
    CHECK_THROWS(CashEntry(1, t1, CashCategory::MonthlyPassRenew, Money{50000}, true), DomainError);

    // CashLedger: entryId tang dan nghiem ngat & truy van nua khoang [from, to)
    CashLedger ledger;
    CHECK_EQ(ledger.nextEntryId(), 1LL);
    CHECK_NOTHROW(ledger.record(e1));
    CHECK_NOTHROW(ledger.record(e2));
    CHECK_EQ(ledger.nextEntryId(), 3LL);
    CHECK_THROWS(ledger.record(CashEntry(2, t3, CashCategory::TicketFee, Money{1000}, true)),
                 DomainError);

    // Bien [t1, t2): bao gom e1 (t1), khong bao gom e2 (t2)
    auto slice = ledger.entriesIn(t1, t2);
    CHECK_EQ(slice.size(), static_cast<std::size_t>(1));
    CHECK_EQ(slice[0].entryId(), 1LL);

    CHECK_THROWS(ledger.entriesIn(t3, t1), DomainError);
}

// Thêm một lượt thẻ lượt vào sổ; có exitAt thì đóng luôn.
void addSession(SessionRegistry& sessions, ZoneType zone, const DateTime& in,
                std::optional<DateTime> exitAt = std::nullopt, ExitReason reason = ExitReason::Normal) {
    const parking::SessionId id = sessions.nextId();
    std::optional<parking::LicensePlate> plate;
    if (zone != ZoneType::Bicycle) plate.emplace("59A1-0000" + std::to_string(id));
    sessions.addOpen(std::make_unique<ParkingSession>(
        id, static_cast<parking::VehicleType>(zone), zone, parking::CardKind::Ticket, "TC-" + std::to_string(id),
        std::move(plate), in, parking::FeeSchedule(parking::FeeScheduleSpec{}),
        std::make_unique<parking::TicketPricingPolicy>()));
    if (exitAt) sessions.close(id, sessions.findById(id)->quoteAt(*exitAt, reason));
}

void testShiftReportAndExporters(const fs::path& tmpDir) {
    SessionRegistry sessions;
    CashLedger ledger;

    const DateTime shift1Start(2026, 12, 16, 6, 0, 0);
    const DateTime shift1End(2026, 12, 16, 12, 0, 0);
    const DateTime shift2End(2026, 12, 16, 18, 0, 0);

    // Xe 1: vao truoc ca 1 (05:30), ra trong ca 1 (09:00) -> ton dau ca + ra binh thuong
    addSession(sessions, ZoneType::Bicycle, DateTime(2026, 12, 16, 5, 30, 0),
               DateTime(2026, 12, 16, 9, 0, 0), ExitReason::Normal);
    // Xe 2: vao trong ca 1 (08:00), ra dung moc 12:00:00 -> thuoc ca 2, cuoi ca 1 van ton bai
    addSession(sessions, ZoneType::Motorbike, DateTime(2026, 12, 16, 8, 0, 0), shift1End,
               ExitReason::LostTicketCard);
    // Xe 3: vao trong ca 1 (10:00), chua ra -> ton cuoi ca 1 & ca 2
    addSession(sessions, ZoneType::Car, DateTime(2026, 12, 16, 10, 0, 0));

    ledger.record(CashEntry(1, DateTime(2026, 12, 16, 9, 0, 0),
                            CashCategory::TicketFee, Money{1000}, true, 1));
    ledger.record(CashEntry(2, DateTime(2026, 12, 16, 11, 0, 0),
                            CashCategory::MonthlyPassRegister, Money{50000}, false));
    ledger.record(CashEntry(3, shift1End,
                            CashCategory::LostTicketFine, Money{50000}, true, 2));

    ShiftReportGenerator gen(sessions, ledger, shift1Start);

    // Preview khong doi moc ca
    ShiftReportData preview = gen.build(ReportMode::Preview, shift1End);
    CHECK_EQ(preview.carriedOver(), 1);
    CHECK_EQ(preview.entries(), 2);
    CHECK_EQ(preview.exits(), 1);
    CHECK_EQ(preview.remainingTotal(), 2);
    CHECK_EQ(preview.remainingInZone(ZoneType::Bicycle), 0);
    CHECK_EQ(preview.remainingInZone(ZoneType::Motorbike), 1);
    CHECK_EQ(preview.remainingInZone(ZoneType::Car), 1);
    CHECK_EQ(preview.gateRevenue().vnd(), 1000LL);
    CHECK_EQ(preview.managementRevenue().vnd(), 50000LL);
    CHECK_EQ(preview.totalRevenue().vnd(), 51000LL);
    CHECK_EQ(preview.normalExits(), 1);
    CHECK_EQ(preview.totalExceptionExits(), 0);
    CHECK_EQ(gen.currentShiftStart(), shift1Start);

    // Fake MemoryReportExporter & FailingReportExporter
    parking::fake::MemoryReportExporter memExporter;
    CHECK_NOTHROW(gen.exportTo(preview, memExporter));
    CHECK_EQ(memExporter.exported().size(), static_cast<std::size_t>(1));

    parking::fake::FailingReportExporter failExporter;
    CHECK_THROWS(gen.exportTo(preview, failExporter), parking::infra::IoError);
    CHECK_EQ(failExporter.attemptCount(), 1);
    CHECK_EQ(gen.currentShiftStart(), shift1Start);  // Loi xuat khong lam doi moc ca

    // Xuat Console, .txt, .csv va chan ghi de
    std::ostringstream oss;
    parking::infra::ConsoleReportExporter consoleExp(oss);
    CHECK_NOTHROW(gen.exportTo(preview, consoleExp));
    CHECK(oss.str().find("Tong doanh thu    : 51000") != std::string::npos);

    const fs::path txtPath = tmpDir / "shift1.txt";
    const fs::path csvPath = tmpDir / "shift1.csv";
    parking::infra::TextFileExporter txtExp(txtPath);
    parking::infra::CsvReportExporter csvExp(csvPath);
    CHECK_NOTHROW(gen.exportTo(preview, txtExp));
    CHECK_NOTHROW(gen.exportTo(preview, csvExp));
    CHECK(fs::exists(txtPath));
    CHECK(fs::exists(csvPath));
    CHECK_THROWS(gen.exportTo(preview, txtExp), parking::infra::IoError);

    // Chot ca 1 -> ca 2 noi tiep [12:00, 18:00), khong chong lan, khong bo sot
    gen.closeShift(shift1End);
    CHECK_EQ(gen.currentShiftStart(), shift1End);
    CHECK_THROWS(gen.build(ReportMode::Preview, shift1Start), DomainError);

    ShiftReportData shift2 = gen.build(ReportMode::CloseShift, shift2End);
    CHECK_EQ(shift2.carriedOver(), 2);  // Khop remainingTotal ca 1
    CHECK_EQ(shift2.entries(), 0);
    CHECK_EQ(shift2.exits(), 1);  // Xe 2 ra dung 12:00:00 tinh cho ca 2
    CHECK_EQ(shift2.remainingTotal(), 1);
    CHECK_EQ(shift2.lostTicketCardExits(), 1);
    CHECK_EQ(shift2.gateRevenue().vnd(), 50000LL);
    CHECK_EQ(shift2.totalRevenue().vnd(), 50000LL);
}

}  // namespace

TEST_CASE(yc3_cash_entry_va_ledger) {
    testCashEntryAndLedger();
}

TEST_CASE(yc3_shift_report_va_exporters) {
    const fs::path tmpDir = fs::path("tests") / "tmp" / "yc3_test";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir, ec);

    testShiftReportAndExporters(tmpDir);

    fs::remove_all(tmpDir, ec);
}

TEST_CASE(yc3_tong_doanh_thu_ca_tran_so) {
    SessionRegistry sessions;
    CashLedger ledger;

    const DateTime shiftStart(2026, 12, 16, 6, 0, 0);
    const DateTime shiftEnd(2026, 12, 16, 12, 0, 0);
    const std::int64_t halfPlus = (std::numeric_limits<std::int64_t>::max() / 2) + 1000;

    ledger.record(CashEntry(1, DateTime(2026, 12, 16, 8, 0, 0),
                            CashCategory::TicketFee, Money{halfPlus}, true, 1));
    ledger.record(CashEntry(2, DateTime(2026, 12, 16, 9, 0, 0),
                            CashCategory::TicketFee, Money{halfPlus}, true, 2));

    ShiftReportGenerator gen(sessions, ledger, shiftStart);
    CHECK_THROWS(gen.build(ReportMode::Preview, shiftEnd), DomainError);
    CHECK_EQ(gen.currentShiftStart(), shiftStart);
}

int test_yc3() {
    RUN_TEST(yc3_cash_entry_va_ledger);
    RUN_TEST(yc3_shift_report_va_exporters);
    RUN_TEST(yc3_tong_doanh_thu_ca_tran_so);
    return 0;
}
