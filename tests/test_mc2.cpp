#include "TestHarness.h"
#include "domain/common/DomainError.h"
#include "domain/port/IStorage.h"
#include "fakes/InMemoryStorage.h"
#include "infrastructure/AtomicFileWriter.h"
#include "infrastructure/FileStorage.h"
#include "infrastructure/IoError.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

namespace {

namespace fs = std::filesystem;

std::string readAll(const fs::path& p) {
    std::ifstream in(p, std::ios::in | std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in),
                       std::istreambuf_iterator<char>());
}

void testAtomicFileWriterRaiiAndModes(const fs::path& tmpDir) {
    using parking::infra::AtomicFileWriter;
    using parking::infra::IoError;
    using parking::infra::OverwriteMode;

    // 1. Duong dan rong bi tu choi
    CHECK_THROWS(AtomicFileWriter("", OverwriteMode::Replace), IoError);

    // 2. RejectIfExists: tao moi thanh cong, ghi de lan 2 bi chan
    const fs::path reportPath = tmpDir / "shift_01.txt";
    {
        AtomicFileWriter w(reportPath, OverwriteMode::RejectIfExists);
        w.write("Noi dung ca 1");
        w.commit();
        CHECK(w.isCommitted());
        CHECK_THROWS(w.write("khong duoc ghi sau commit"), IoError);
    }
    CHECK(fs::exists(reportPath));
    CHECK(!fs::exists(reportPath.string() + ".tmp"));
    CHECK_EQ(readAll(reportPath), std::string("Noi dung ca 1"));

    CHECK_THROWS(AtomicFileWriter(reportPath, OverwriteMode::RejectIfExists), IoError);
    CHECK_EQ(readAll(reportPath), std::string("Noi dung ca 1"));

    // 3. RAII rollback: huy truoc commit() phai tu xoa .tmp va giu nguyen tep cu
    const fs::path snapPath = tmpDir / "lot_state.dat";
    {
        AtomicFileWriter w(snapPath, OverwriteMode::Replace);
        w.write("SNAPSHOT_V1");
        w.commit();
    }
    CHECK_EQ(readAll(snapPath), std::string("SNAPSHOT_V1"));

    {
        AtomicFileWriter aborted(snapPath, OverwriteMode::Replace);
        aborted.write("SNAPSHOT_CORRUPTED_PARTIAL");
        CHECK(fs::exists(aborted.tempPath()));
        // Khong goi commit() -> destructor tu dong dong FILE* va xoa .tmp
    }
    CHECK(!fs::exists(snapPath.string() + ".tmp"));
    CHECK_EQ(readAll(snapPath), std::string("SNAPSHOT_V1"));

    // 4. Replace: ghi de nguyen tu thanh cong
    {
        AtomicFileWriter w(snapPath, OverwriteMode::Replace);
        w.write("SNAPSHOT_V2");
        w.commit();
    }
    CHECK_EQ(readAll(snapPath), std::string("SNAPSHOT_V2"));
}

void testFileStorage(const fs::path& tmpDir) {
    using parking::DomainError;
    using parking::infra::FileStorage;
    using parking::infra::IoError;

    const fs::path dataDir = tmpDir / "storage_data";
    FileStorage storage(dataDir);

    // 1. Chua luu snapshot -> nullopt
    CHECK(!storage.loadSnapshot().has_value());

    // 2. Luu va doc snapshot rong "" khac voi nullopt
    CHECK_NOTHROW(storage.saveSnapshot(""));
    auto emptySnap = storage.loadSnapshot();
    CHECK(emptySnap.has_value());
    if (emptySnap.has_value()) {
        CHECK_EQ(*emptySnap, std::string(""));
    }

    // 3. Luu va ghi de snapshot moi
    CHECK_NOTHROW(storage.saveSnapshot("ZONE|Motorbike|10|2"));
    auto loaded = storage.loadSnapshot();
    CHECK(loaded.has_value());
    if (loaded.has_value()) {
        CHECK_EQ(*loaded, std::string("ZONE|Motorbike|10|2"));
    }
    CHECK_EQ(storage.snapshotPath().filename().string(), std::string("lot_state.dat"));

    // 4. Ghi noi events.log & tu choi du lieu sai cam ket
    CHECK_NOTHROW(storage.appendEvent("2026-12-16 08:00:00|ENTER|59A1-12345"));
    CHECK_NOTHROW(storage.appendEvent("2026-12-16 09:00:00|EXIT|59A1-12345"));
    CHECK_THROWS(storage.appendEvent(""), DomainError);
    CHECK_THROWS(storage.appendEvent("dong1\ndong2"), DomainError);
    CHECK_THROWS(storage.appendEvent("dong1\rdong2"), DomainError);

    const std::string logContent = readAll(storage.eventsPath());
    CHECK_EQ(logContent,
             std::string("2026-12-16 08:00:00|ENTER|59A1-12345\n"
                         "2026-12-16 09:00:00|EXIT|59A1-12345\n"));

    // 5. Constructor 2 tham so (snapshotPath, eventsPath) dung nhu main.cpp
    const fs::path explicitSnap = tmpDir / "explicit" / "lot_state.dat";
    const fs::path explicitEvents = tmpDir / "explicit" / "events.log";
    FileStorage explicitStorage(explicitSnap, explicitEvents);
    CHECK_EQ(explicitStorage.snapshotPath(), explicitSnap);
    CHECK_EQ(explicitStorage.eventsPath(), explicitEvents);
    CHECK_NOTHROW(explicitStorage.saveSnapshot("SNAP_EXPLICIT"));
    CHECK_EQ(*explicitStorage.loadSnapshot(), std::string("SNAP_EXPLICIT"));

    // 6. Duong dan rong nem IoError
    CHECK_THROWS(FileStorage(fs::path("")), IoError);
}

void testInMemoryStorageFake() {
    using parking::DomainError;
    using parking::fake::InMemoryStorage;
    using parking::infra::IoError;

    InMemoryStorage mem;
    parking::IStorage& storage = mem;

    CHECK(!storage.loadSnapshot().has_value());
    CHECK_NOTHROW(storage.saveSnapshot("SNAP_1"));
    CHECK_EQ(*storage.loadSnapshot(), std::string("SNAP_1"));

    // Tiem loi ghi snapshot -> nem IoError va giu nguyen SNAP_1
    mem.setFailNextSnapshotWrite(true);
    CHECK_THROWS(storage.saveSnapshot("SNAP_2_FAIL"), IoError);
    CHECK_EQ(*storage.loadSnapshot(), std::string("SNAP_1"));

    // Tiem loi ghi event -> nem IoError va khong them vao events()
    CHECK_NOTHROW(storage.appendEvent("EV_1"));
    mem.setFailNextWrite(true);
    CHECK_THROWS(storage.appendEvent("EV_2_FAIL"), IoError);
    CHECK_EQ(mem.events().size(), static_cast<std::size_t>(1));
    CHECK_EQ(mem.events()[0], std::string("EV_1"));

    // Vi pham cam ket dau vao -> nem DomainError
    CHECK_THROWS(storage.appendEvent(""), DomainError);
    CHECK_THROWS(storage.appendEvent("bad\nline"), DomainError);
}

}  // namespace

TEST_CASE(mc2_atomic_file_writer_va_file_storage) {
    const fs::path tmpDir = fs::path("tests") / "tmp" / "mc2_test";
    std::error_code ec;
    fs::remove_all(tmpDir, ec);
    fs::create_directories(tmpDir, ec);

    testAtomicFileWriterRaiiAndModes(tmpDir);
    testFileStorage(tmpDir);

    fs::remove_all(tmpDir, ec);
}

TEST_CASE(mc2_in_memory_storage_fake) {
    testInMemoryStorageFake();
}

int test_mc2() {
    RUN_TEST(mc2_atomic_file_writer_va_file_storage);
    RUN_TEST(mc2_in_memory_storage_fake);
    return 0;
}
