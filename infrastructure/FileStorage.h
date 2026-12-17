#ifndef PARKING_INFRASTRUCTURE_FILE_STORAGE_H
#define PARKING_INFRASTRUCTURE_FILE_STORAGE_H

#include "../domain/IStorage.h"
#include "AtomicFileWriter.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <utility>

namespace parking {

// Cam ket (MC2 & D3):
// - Cai dat IStorage tren he thong tep:
//   + events.log: ghi noi (append) bang std::ofstream (RAII)
//   + lot.dat: ghi thay the nguyen tu bang AtomicFileWriter (WriteMode::ReplaceExisting)
// - Khong de lai tep .tmp hay ban chup ghi do khi co loi giua chung.
// - Khong chua quyet dinh nghiep vu, chi thuc hien doc/ghi va bao ve tinh toan ven dong su kien.
class FileStorage : public IStorage {
public:
    explicit FileStorage(std::filesystem::path dataDir = "data")
        : eventsPath_(dataDir / "events.log"),
          snapshotPath_(dataDir / "lot.dat") {
        if (dataDir.empty()) {
            throw std::invalid_argument(
                "FileStorage: thu muc du lieu khong duoc rong (dung \".\" cho thu muc hien tai)");
        }
    }

    FileStorage(std::filesystem::path eventsPath,
                std::filesystem::path snapshotPath)
        : eventsPath_(std::move(eventsPath)),
          snapshotPath_(std::move(snapshotPath)) {
        if (eventsPath_.empty() || snapshotPath_.empty()) {
            throw std::invalid_argument(
                "FileStorage: duong dan tep su kien va ban chup khong duoc rong");
        }
    }

    void appendEvent(const std::string& eventRecord) override {
        validateEventRecord(eventRecord);
        ensureParentDirectory(eventsPath_);

        // std::ofstream la RAII: tu dong dong tep ngay ca khi nem ngoai le
        std::ofstream out(eventsPath_,
                          std::ios::out | std::ios::app | std::ios::binary);
        if (!out.is_open()) {
            throw std::runtime_error(
                "FileStorage::appendEvent: khong mo duoc tep su kien: " +
                eventsPath_.string());
        }

        out << eventRecord << '\n';
        out.flush();
        const bool writeOk = static_cast<bool>(out);
        out.close();

        if (!writeOk || out.fail()) {
            throw std::runtime_error(
                "FileStorage::appendEvent: loi ghi/dong tep su kien: " +
                eventsPath_.string());
        }
    }

    void saveSnapshot(const std::string& snapshotData) override {
        ensureParentDirectory(snapshotPath_);

        // Ghi qua tep tam va rename nguyen tu; neu loi truoc commit(),
        // ~AtomicFileWriter() se dong FILE* va xoa tep .tmp.
        AtomicFileWriter writer(snapshotPath_.string(), WriteMode::ReplaceExisting);
        writer.write(snapshotData);
        writer.commit();
    }

    std::optional<std::string> loadSnapshot() const override {
        std::error_code ec;
        const bool exists = std::filesystem::exists(snapshotPath_, ec);
        if (ec) {
            throw std::runtime_error(
                "FileStorage::loadSnapshot: khong kiem tra duoc tep ban chup: " +
                snapshotPath_.string() + " (" + ec.message() + ")");
        }
        if (!exists) {
            // Khoi dong lan dau (chua tung luu): tra ve nullopt, khong tu tao thu muc
            return std::nullopt;
        }

        const bool isFile = std::filesystem::is_regular_file(snapshotPath_, ec);
        if (ec || !isFile) {
            throw std::runtime_error(
                "FileStorage::loadSnapshot: duong dan khong phai tep hop le: " +
                snapshotPath_.string());
        }

        std::ifstream in(snapshotPath_, std::ios::in | std::ios::binary);
        if (!in.is_open()) {
            throw std::runtime_error(
                "FileStorage::loadSnapshot: khong mo duoc tep ban chup: " +
                snapshotPath_.string());
        }

        // Dung istreambuf_iterator de phan biet ro tep rong "" (ton tai) voi nullopt (chua co tep)
        std::string content;
        content.assign(std::istreambuf_iterator<char>(in),
                       std::istreambuf_iterator<char>());
        if (in.bad()) {
            throw std::runtime_error(
                "FileStorage::loadSnapshot: loi doc tep ban chup: " +
                snapshotPath_.string());
        }
        return content;
    }

    const std::filesystem::path& eventsPath() const { return eventsPath_; }
    const std::filesystem::path& snapshotPath() const { return snapshotPath_; }

private:
    static void validateEventRecord(const std::string& eventRecord) {
        if (eventRecord.empty()) {
            throw std::invalid_argument(
                "FileStorage::appendEvent: ban ghi su kien khong duoc rong");
        }
        if (eventRecord.find('\n') != std::string::npos ||
            eventRecord.find('\r') != std::string::npos) {
            throw std::invalid_argument(
                "FileStorage::appendEvent: ban ghi su kien khong duoc chua '\\n' hoac '\\r'");
        }
    }

    static void ensureParentDirectory(const std::filesystem::path& filePath) {
        const std::filesystem::path parent = filePath.parent_path();
        if (parent.empty()) {
            return;
        }
        std::error_code ec;
        std::filesystem::create_directories(parent, ec);
        if (ec) {
            throw std::runtime_error(
                "FileStorage: khong tao duoc thu muc cha: " +
                parent.string() + " (" + ec.message() + ")");
        }
    }

    std::filesystem::path eventsPath_;
    std::filesystem::path snapshotPath_;
};

} 
#endif 