#ifndef PARKING_INFRA_ATOMIC_FILE_WRITER_H
#define PARKING_INFRA_ATOMIC_FILE_WRITER_H

#include <cstdio>
#include <filesystem>
#include <string>

namespace parking::infra {

enum class OverwriteMode {
    RejectIfExists,  // Dùng cho báo cáo ca (YC3): cấm ghi đè tệp cũ
    Replace          // Dùng cho snapshot (MC2): cho phép ghi đè nguyên tử
};

// CAM KẾT (Ngoại lệ có lý do của Rule of Zero):
// - Quản lý tài nguyên std::FILE* và tệp tạm .tmp theo RAII; cấm copy/move (= delete).
// - Chỉ đổi tên sang tệp đích khi commit(); nếu hủy trước commit() thì tự đóng tệp và xóa .tmp (noexcept).
class AtomicFileWriter {
public:
    AtomicFileWriter(std::filesystem::path targetPath, OverwriteMode mode);

    AtomicFileWriter(const AtomicFileWriter&) = delete;
    AtomicFileWriter& operator=(const AtomicFileWriter&) = delete;
    AtomicFileWriter(AtomicFileWriter&&) = delete;
    AtomicFileWriter& operator=(AtomicFileWriter&&) = delete;

    ~AtomicFileWriter() noexcept;

    void write(const std::string& content);
    void commit();

    bool isCommitted() const { return committed_; }
    const std::filesystem::path& targetPath() const { return targetPath_; }
    const std::filesystem::path& tempPath() const { return tempPath_; }

private:
    std::filesystem::path targetPath_;
    std::filesystem::path tempPath_;
    OverwriteMode mode_;
    std::FILE* file_;
    bool committed_;
};

}  // namespace parking::infra

#endif  // PARKING_INFRA_ATOMIC_FILE_WRITER_H
