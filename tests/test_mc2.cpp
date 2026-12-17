#include "../domain/IStorage.h"
#include "../infrastructure/FileStorage.h"
#include "fakes/InMemoryStorage.h"
#include <cassert>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

using parking::FileStorage;
using parking::InMemoryStorage;
using parking::IStorage;

static void testInMemoryStorage() {
    InMemoryStorage fake;
    IStorage& storage = fake; // Kiem chung goi da hinh qua interface

    // 1. Chua luu bao gio -> nullopt
    assert(!storage.loadSnapshot().has_value());
    assert(fake.loadCallCount() == 1);

    // 2. Ca hop le: ghi su kien va luu/ghi de snapshot
    storage.appendEvent("SHIFT_CLOSED|2026-12-16 12:00:00");
    storage.appendEvent("EXIT|session=1|amount=4000");
    assert(fake.events().size() == 2);
    assert(fake.events()[0] == "SHIFT_CLOSED|2026-12-16 12:00:00");

    storage.saveSnapshot("v1");
    assert(storage.loadSnapshot().value() == "v1");
    storage.saveSnapshot("v2");
    assert(storage.loadSnapshot().value() == "v2");

    // 3. Ca vi pham: su kien rong hoac chua xuong dong bi tu choi va khong lam ban du lieu
    bool threw = false;
    try {
        storage.appendEvent("");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    threw = false;
    try {
        storage.appendEvent("BAD\nLINE");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    threw = false;
    try {
        storage.appendEvent("BAD\rLINE");
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);
    assert(fake.events().size() == 2);

    // 4. Tiem loi: failNextWrite lam loi dung 1 lan, khong doi trang thai
    fake.setFailNextWrite(true);
    threw = false;
    try {
        storage.appendEvent("WILL_FAIL");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);
    assert(fake.events().size() == 2);

    storage.appendEvent("AFTER_RECOVERY");
    assert(fake.events().size() == 3);

    // 5. Tiem loi rieng cho saveSnapshot: giu nguyen ban chup cu "v2"
    fake.setFailNextSnapshotWrite(true);
    threw = false;
    try {
        storage.saveSnapshot("v3_broken");
    } catch (const std::runtime_error&) {
        threw = true;
    }
    assert(threw);
    assert(storage.loadSnapshot().value() == "v2");
}

static void testFileStorage() {
    const std::filesystem::path tmpDir = "test_mc2_tmp";
    std::error_code ec;
    std::filesystem::remove_all(tmpDir, ec);

    {
        FileStorage fs(tmpDir);
        IStorage& storage = fs;

        // 1. Thu muc chua ton tai -> nullopt (khong nem loi, khong tu tao thu muc)
        assert(!storage.loadSnapshot().has_value());
        assert(!std::filesystem::exists(tmpDir));

        // 2. Ghi noi events.log (tu tao thu muc con)
        storage.appendEvent("EVT_1");
        storage.appendEvent("EVT_2");

        std::ifstream in(fs.eventsPath());
        assert(in.is_open());
        std::vector<std::string> lines;
        std::string line;
        while (std::getline(in, line)) {
            lines.push_back(line);
        }
        assert(lines.size() == 2);
        assert(lines[0] == "EVT_1");
        assert(lines[1] == "EVT_2");

        // 3. Tu choi du lieu sai truoc khi cham tep
        bool threw = false;
        try {
            storage.appendEvent("");
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);

        threw = false;
        try {
            storage.appendEvent("A\nB");
        } catch (const std::invalid_argument&) {
            threw = true;
        }
        assert(threw);

        // 4. Luu snapshot nguyen tu va ghi de lan 2, khong de lai .tmp
        storage.saveSnapshot("snapshot-1");
        assert(storage.loadSnapshot().value() == "snapshot-1");
        assert(!std::filesystem::exists(tmpDir / "lot.dat.tmp"));

        storage.saveSnapshot("snapshot-2\nline-2");
        assert(storage.loadSnapshot().value() == "snapshot-2\nline-2");
        assert(!std::filesystem::exists(tmpDir / "lot.dat.tmp"));

        // 5. Ca bien: tep ton tai nhung rong "" van phan biet duoc voi nullopt
        storage.saveSnapshot("");
        const auto emptySnap = storage.loadSnapshot();
        assert(emptySnap.has_value());
        assert(emptySnap->empty());
    }

    // 6. Ca vi pham duong dan rong
    bool threw = false;
    try {
        FileStorage bad("");
        (void)bad;
    } catch (const std::invalid_argument&) {
        threw = true;
    }
    assert(threw);

    std::filesystem::remove_all(tmpDir, ec);
}

int main() {
    testInMemoryStorage();
    testFileStorage();
    std::cout << "All MC2 storage tests passed!\n";
    return 0;
}