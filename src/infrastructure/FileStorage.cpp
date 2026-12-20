#include "infrastructure/FileStorage.h"

#include "domain/common/DomainError.h"
#include "infrastructure/AtomicFileWriter.h"
#include "infrastructure/IoError.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>

namespace parking::infra {

FileStorage::FileStorage(std::filesystem::path dataDir)
    : snapshotPath_(dataDir / "lot_state.dat"),
      eventsPath_(dataDir / "events.log") {
    if (dataDir.empty()) {
        throw IoError("FileStorage: thư mục dữ liệu không được rỗng");
    }
}

FileStorage::FileStorage(std::filesystem::path snapshotPath, std::filesystem::path eventsPath)
    : snapshotPath_(std::move(snapshotPath)),
      eventsPath_(std::move(eventsPath)) {
    if (snapshotPath_.empty() || eventsPath_.empty()) {
        throw IoError("FileStorage: đường dẫn tệp bản chụp và sự kiện không được rỗng");
    }
}

void FileStorage::saveSnapshot(const std::string& snapshotData) {
    ensureParentDirectory(snapshotPath_);
    AtomicFileWriter writer(snapshotPath_, OverwriteMode::Replace);
    writer.write(snapshotData);
    writer.commit();
}

std::optional<std::string> FileStorage::loadSnapshot() const {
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
        throw IoError("FileStorage::loadSnapshot: đường dẫn không phải tệp hợp lệ: " +
                      snapshotPath_.string());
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

void FileStorage::appendEvent(const std::string& eventRecord) {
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

void FileStorage::validateEventRecord(const std::string& eventRecord) {
    if (eventRecord.empty()) {
        throw parking::DomainError("FileStorage::appendEvent: bản ghi sự kiện không được rỗng");
    }
    if (eventRecord.find('\n') != std::string::npos ||
        eventRecord.find('\r') != std::string::npos) {
        throw parking::DomainError(
            "FileStorage::appendEvent: bản ghi sự kiện không được chứa xuống dòng");
    }
}

void FileStorage::ensureParentDirectory(const std::filesystem::path& filePath) {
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

}  // namespace parking::infra
