#include "../domain/CashEntry.h"
#include "../domain/CashLedger.h"
#include "../domain/ShiftReportGenerator.h"
#include "../infrastructure/AtomicFileWriter.h"
#include "../infrastructure/ReportExporters.h"

#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <memory>
#include <sstream>
#include <stdexcept>
#include <string>

using namespace parking;

static void testCashEntryAndLedgerInvariants() {
    DateTime t1{2026, 12, 16, 8, 0, 0};
    DateTime t2{2026, 12, 16, 12, 0, 0};

    // amount == 0 -> bi tu choi
    bool threw = false;
    try {
        CashEntry bad(1, t1, CashCategory::TicketFee, Money{0}, true, 1);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    // Khoan the thang nhung collectedAtGate == true -> bi tu choi
    threw = false;
    try {
        CashEntry bad(1, t1, CashCategory::MonthlyPassRegister, Money{100000}, true);
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    // CashLedger: truy van nua khoang [t1, t2)
    CashLedger ledger;
    ledger.record(CashEntry(1, t1, CashCategory::TicketFee, Money{4000}, true, 1));
    ledger.record(CashEntry(2, t2, CashCategory::TicketFee, Money{20000}, true, 2));

    auto inShift1 = ledger.entriesIn(t1, t2);
    assert(inShift1.size() == 1);
    assert(inShift1[0].entryId() == 1);

    // entryId khong tang dan -> bi tu choi
    threw = false;
    try {
        ledger.record(CashEntry(2, t2, CashCategory::OvernightFee, Money{50000}, true, 2));
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
}

static void testShiftBoundaryAndPreview() {
    SessionRegistry sessions;
    CashLedger ledger;

    DateTime shift1Start{2026, 12, 16, 6, 0, 0};
    DateTime shift1End{2026, 12, 16, 12, 0, 0};
    DateTime shift2End{2026, 12, 16, 18, 0, 0};

    // Xe 1: vao truoc ca 1 (05:30), ra trong ca 1 (09:00) -> ton dau ca + ra trong ca 1
    auto& s1 = sessions.addSession(std::make_unique<ParkingSession>(
        1, ZoneType::Motorbike, DateTime{2026, 12, 16, 5, 30, 0}));
    s1.close(DateTime{2026, 12, 16, 9, 0, 0}, ExitReason::Normal);
    ledger.record(CashEntry(1, DateTime{2026, 12, 16, 9, 0, 0},
                            CashCategory::TicketFee, Money{4000}, true, 1));

    // Xe 2: vao 11:59:59 (thuoc ca 1), van con trong bai
    sessions.addSession(std::make_unique<ParkingSession>(
        2, ZoneType::Car, DateTime{2026, 12, 16, 11, 59, 59}));

    // Xe 3: vao dung 12:00:00 (phai thuoc ca 2, KHONG thuoc ca 1)
    sessions.addSession(std::make_unique<ParkingSession>(
        3, ZoneType::Bicycle, DateTime{2026, 12, 16, 12, 0, 0}));

    // Khoan the thang thu tai quan ly luc 10:00
    ledger.record(CashEntry(2, DateTime{2026, 12, 16, 10, 0, 0},
                            CashCategory::MonthlyPassRegister, Money{100000}, false));

    ShiftReportGenerator gen(sessions, ledger, shift1Start);

    // Xem giua ca (Preview) khong doi moc ca
    auto preview = gen.build(ReportMode::Preview, shift1End);
    assert(gen.currentShiftStart() == shift1Start);
    assert(preview.carriedOver() == 1);
    assert(preview.entries() == 1);      // chi tinh xe 2 (11:59:59)
    assert(preview.exits() == 1);        // xe 1
    assert(preview.remainingTotal() == 1);
    assert(preview.remainingInZone(ZoneType::Car) == 1);
    assert(preview.gateRevenue() == Money{4000});
    assert(preview.managementRevenue() == Money{100000});
    assert(preview.totalRevenue() == Money{104000});

    // Loi xuat tep voi FailingReportExporter -> moc ca khong doi
    FailingReportExporter failing;
    bool threw = false;
    try {
        gen.exportTo(preview, failing);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);
    assert(gen.currentShiftStart() == shift1Start);

    // Chot ca 1 thanh cong -> ca 2 bat dau tu 12:00:00
    MemoryReportExporter mem;
    auto close1 = gen.build(ReportMode::CloseShift, shift1End);
    gen.exportTo(close1, mem);
    gen.closeShift(shift1End);
    assert(gen.currentShiftStart() == shift1End);
    assert(mem.callCount() == 1);

    // Ca 2 [12:00:00, 18:00:00): xe 2 la ton dau ca, xe 3 la vao trong ca 2
    auto shift2 = gen.build(ReportMode::Preview, shift2End);
    assert(shift2.carriedOver() == 1);
    assert(shift2.entries() == 1);
    assert(shift2.exits() == 0);
    assert(shift2.remainingTotal() == 2);
    assert(shift2.remainingInZone(ZoneType::Car) == 1);
    assert(shift2.remainingInZone(ZoneType::Bicycle) == 1);
}

static void testAtomicFileWriterAndExporters() {
    namespace fs = std::filesystem;
    fs::path testDir = "tmp_yc3_test_out";
    fs::remove_all(testDir);

    // 1. Test RAII rollback khi nem ngoai le truoc commit()
    fs::path rollbackTarget = testDir / "rollback.txt";
    fs::path rollbackTmp = rollbackTarget.string() + ".tmp";
    try {
        AtomicFileWriter writer(rollbackTarget, WriteMode::CreateNewOnly);
        writer.write("du lieu do dang");
        throw std::runtime_error("Loi giua chung");
    } catch (const std::runtime_error&) {
        // expected
    }
    assert(!fs::exists(rollbackTarget));
    assert(!fs::exists(rollbackTmp));

    // 2. Test TextFileExporter & CsvReportExporter khong cho ghi de
    SessionRegistry sessions;
    CashLedger ledger;
    ShiftReportGenerator gen(sessions, ledger, DateTime{2026, 12, 16, 6, 0, 0});
    auto data = gen.build(ReportMode::CloseShift, DateTime{2026, 12, 16, 12, 0, 0});

    fs::path txtPath = testDir / "shift1.txt";
    fs::path csvPath = testDir / "shift1.csv";

    TextFileExporter txtExp(txtPath);
    CsvReportExporter csvExp(csvPath);
    txtExp.exportReport(data);
    csvExp.exportReport(data);

    assert(fs::exists(txtPath));
    assert(fs::exists(csvPath));

    // Xuat trung ten -> bi tu choi, tep cu khong doi
    bool threw = false;
    try {
        txtExp.exportReport(data);
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);

    // Xuat ra ConsoleReportExporter
    std::ostringstream consoleOut;
    ConsoleReportExporter consoleExp(consoleOut);
    consoleExp.exportReport(data);
    assert(!consoleOut.str().empty());

    fs::remove_all(testDir);
}

int main() {
    testCashEntryAndLedgerInvariants();
    testShiftBoundaryAndPreview();
    testAtomicFileWriterAndExporters();
    std::cout << "All YC3 tests passed!\n";
    return 0;
}
