#ifndef PARKING_INFRA_FILESTORAGE_H
#define PARKING_INFRA_FILESTORAGE_H

#include <string>

#include "domain/port/IStorage.h"

namespace parking::infra {

// Bản thật của IStorage. Tệp mở/đóng theo RAII (std::ofstream/ifstream).
// TODO (Phong): thay phần ghi snapshot bằng AtomicFileWriter (tệp tạm + đổi tên nguyên tử)
// và dùng IoError cho mọi lỗi I/O.
class FileStorage final : public IStorage {
public:
    FileStorage(std::string snapshotPath, std::string eventLogPath);

    void saveSnapshot(const std::string& data) override;
    std::optional<std::string> loadSnapshot() override;
    void appendEvent(const std::string& line) override;

private:
    std::string snapshotPath_;
    std::string eventLogPath_;
};

}  // namespace parking::infra

#endif
