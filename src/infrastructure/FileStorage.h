#ifndef PARKING_INFRA_FILESTORAGE_H
#define PARKING_INFRA_FILESTORAGE_H

#include "domain/port/IStorage.h"

#include <filesystem>
#include <optional>
#include <string>

namespace parking::infra {

// CAM KẾT:
// - Cài đặt IStorage trên hệ thống tệp:
//   + events.log: ghi nối (append) bằng std::ofstream (RAII).
//   + lot_state.dat: ghi thay thế nguyên tử bằng AtomicFileWriter (OverwriteMode::Replace).
// - Không để lại tệp .tmp hay bản chụp ghi dở khi có lỗi; không chứa quy tắc nghiệp vụ.
class FileStorage final : public parking::IStorage {
public:
    explicit FileStorage(std::filesystem::path dataDir = "data");
    FileStorage(std::filesystem::path snapshotPath, std::filesystem::path eventsPath);

    void saveSnapshot(const std::string& snapshotData) override;
    std::optional<std::string> loadSnapshot() const override;
    void appendEvent(const std::string& eventRecord) override;

    const std::filesystem::path& eventsPath() const { return eventsPath_; }
    const std::filesystem::path& snapshotPath() const { return snapshotPath_; }

private:
    static void validateEventRecord(const std::string& eventRecord);
    static void ensureParentDirectory(const std::filesystem::path& filePath);

    std::filesystem::path snapshotPath_;
    std::filesystem::path eventsPath_;
};

}  // namespace parking::infra

#endif  // PARKING_INFRA_FILESTORAGE_H
