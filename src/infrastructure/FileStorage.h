#ifndef PARKING_INFRA_FILE_STORAGE_H
#define PARKING_INFRA_FILE_STORAGE_H

#include "domain/common/DomainError.h"
#include "domain/port/IStorage.h"
#include "infrastructure/AtomicFileWriter.h"
#include "infrastructure/IoError.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <utility>

namespace parking::infra {

// CAM KẾT:
// - Cài đặt IStorage trên hệ thống tệp:
//   + events.log: ghi nối (append) bằng std::ofstream (RAII).
//   + lot_state.dat: ghi thay thế nguyên tử bằng AtomicFileWriter (OverwriteMode::Replace).
// - Không để lại tệp .tmp hay bản chụp ghi dở khi có lỗi; không chứa quy tắc nghiệp vụ.
class FileStorage final : public parking::IStorage {
public:
    explicit FileStorage(std::filesystem::path dataDir = "data")
        : eventsPath_(dataDir / "events.log"),
          snapshotPath_(dataDir / "lot_state.dat") {
        if (dataDir.empty()) {
            throw IoError("FileStorage: thư mục dữ liệu không được rỗng");
        }
    }

    FileStorage(std::filesystem::path eventsPath,
                std::filesystem::path snapshotPath)
        : eventsPath_(std::move(eventsPath)),
          snapshotPath_(std::move(snapshotPath)) {
        if (eventsPath_.empty() || snapshotPath_.empty()) {
            throw IoError("FileStorage: đường dẫn tệp sự kiện và bản chụp không được rỗng");
        }
    }

    void appendEvent(const std::string& eventRecord) override {
        validateEventRecord(eventRecord);
        ensureParentDirectory(eventsPath_);

        std::ofstream out(eventsPath_, std::ios::out | std::ios::app | std::ios::binary);
        if (!out.is_open()) {
            throw IoError("FileStorage::appendEvent: không mở được tệp: " + eventsPath_.string());
        }

        out << eventRecord << '\n';
        out.flush();
        const bool writeOk = static_cast<bool>(out);
        out.close();

        if (!writeOk || out.fail()) {
            throw IoError("FileStorage::appendEvent: lỗi ghi/đóng tệp: " + eventsPath_.string());
        }
    }

    void saveSnapshot(const std::string& snapshotData) override {
        ensureParentDirectory(snapshotPath_);
        AtomicFileWriter writer(snapshotPath_, OverwriteMode::Replace);
        writer.write(snapshotData);
        writer.commit();
    }

    std::optional<std::string> loadSnapshot() const override {
        std::error_code ec;
        const bool exists = std::filesystem::exists(snapshotPath_, ec);
        if (ec) {
            throw IoError("FileStorage::loadSnapshot: không kiểm tra được tệp: " + ec.message());
        }
        if (!exists) {
            return std::nullopt;
        }

        const bool isFile = std::filesystem::is_regular_file(snapshotPath_, ec);
        if (ec || !isFile) {
            throw IoError("FileStorage::loadSnapshot: đường dẫn không phải tệp hợp lệ: " + snapshotPath_.string());
        }

        std::ifstream in(snapshotPath_, std::ios::in | std::ios::binary);
        if (!in.is_open()) {
            throw IoError("FileStorage::loadSnapshot: không mở được tệp: " + snapshotPath_.string());
        }

        std::string content;
        content.assign(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
        if (in.bad()) {
            throw IoError("FileStorage::loadSnapshot: lỗi đọc tệp: " + snapshotPath_.string());
        }
        return content;
    }

    const std::filesystem::path& eventsPath() const { return eventsPath_; }
    const std::filesystem::path& snapshotPath() const { return snapshotPath_; }

private:
    static void validateEventRecord(const std::string& eventRecord) {
        if (eventRecord.empty()) {
            throw parking::DomainError("FileStorage::appendEvent: bản ghi sự kiện không được rỗng");
        }
        if (eventRecord.find('\n') != std::string::npos ||
            eventRecord.find('\r') != std::string::npos) {
            throw parking::DomainError("FileStorage::appendEvent: bản ghi sự kiện không được chứa xuống dòng");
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
            throw IoError("FileStorage: không tạo được thư mục cha: " + ec.message());
        }
    }

    std::filesystem::path eventsPath_;
    std::filesystem::path snapshotPath_;
};

} // namespace parking::infra

#endif // PARKING_INFRA_FILE_STORAGE_H
