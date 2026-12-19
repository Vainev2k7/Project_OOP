#ifndef PARKING_INFRA_ATOMIC_FILE_WRITER_H
#define PARKING_INFRA_ATOMIC_FILE_WRITER_H

#include "infrastructure/IoError.h"

#include <cstdio>
#include <filesystem>
#include <string>
#include <utility>

namespace parking::infra {

enum class OverwriteMode {
    RejectIfExists, // Dùng cho báo cáo ca (YC3): cấm ghi đè tệp cũ
    Replace         // Dùng cho snapshot (MC2): cho phép ghi đè nguyên tử
};

// CAM KẾT (Ngoại lệ có lý do của Rule of Zero):
// - Quản lý tài nguyên std::FILE* và tệp tạm .tmp theo RAII; cấm copy/move (= delete).
// - Chỉ đổi tên sang tệp đích khi commit(); nếu hủy trước commit() thì tự đóng tệp và xóa .tmp (noexcept).
class AtomicFileWriter {
public:
    AtomicFileWriter(std::filesystem::path targetPath, OverwriteMode mode)
        : targetPath_(std::move(targetPath)),
          tempPath_(targetPath_.string() + ".tmp"),
          mode_(mode),
          file_(nullptr),
          committed_(false) {
        if (targetPath_.empty()) {
            throw IoError("AtomicFileWriter: đường dẫn tệp đích rỗng");
        }

        if (mode_ == OverwriteMode::RejectIfExists && std::filesystem::exists(targetPath_)) {
            throw IoError("AtomicFileWriter: tệp đã tồn tại, không được ghi đè: " + targetPath_.string());
        }

        if (targetPath_.has_parent_path()) {
            std::error_code ec;
            std::filesystem::create_directories(targetPath_.parent_path(), ec);
            if (ec) {
                throw IoError("AtomicFileWriter: không tạo được thư mục cha: " + ec.message());
            }
        }

        file_ = std::fopen(tempPath_.string().c_str(), "wb");
        if (!file_) {
            throw IoError("AtomicFileWriter: không thể tạo tệp tạm: " + tempPath_.string());
        }
    }

    AtomicFileWriter(const AtomicFileWriter&) = delete;
    AtomicFileWriter& operator=(const AtomicFileWriter&) = delete;
    AtomicFileWriter(AtomicFileWriter&&) = delete;
    AtomicFileWriter& operator=(AtomicFileWriter&&) = delete;

    ~AtomicFileWriter() noexcept {
        if (file_ != nullptr) {
            std::fclose(file_);
            file_ = nullptr;
        }
        if (!committed_) {
            std::error_code ec;
            std::filesystem::remove(tempPath_, ec);
        }
    }

    void write(const std::string& content) {
        if (committed_ || file_ == nullptr) {
            throw IoError("AtomicFileWriter::write: tệp đã đóng hoặc đã commit");
        }
        if (!content.empty()) {
            const std::size_t written = std::fwrite(content.data(), 1, content.size(), file_);
            if (written != content.size()) {
                throw IoError("AtomicFileWriter::write: lỗi ghi dữ liệu vào tệp tạm");
            }
        }
    }

    void commit() {
        if (committed_) {
            return;
        }
        if (file_ == nullptr) {
            throw IoError("AtomicFileWriter::commit: tệp tạm không hợp lệ");
        }

        const bool flushOk = (std::fflush(file_) == 0);
        const bool closeOk = (std::fclose(file_) == 0);
        file_ = nullptr;

        if (!flushOk || !closeOk) {
            throw IoError("AtomicFileWriter::commit: lỗi flush/đóng tệp tạm");
        }

        if (mode_ == OverwriteMode::RejectIfExists && std::filesystem::exists(targetPath_)) {
            throw IoError("AtomicFileWriter::commit: tệp đích đã tồn tại: " + targetPath_.string());
        }

        std::error_code ec;
        if (mode_ == OverwriteMode::Replace && std::filesystem::exists(targetPath_, ec)) {
            std::filesystem::remove(targetPath_, ec);
            if (ec) {
                throw IoError("AtomicFileWriter::commit: không thể thay thế tệp cũ: " + ec.message());
            }
        }

        std::filesystem::rename(tempPath_, targetPath_, ec);
        if (ec) {
            throw IoError("AtomicFileWriter::commit: lỗi đổi tên tệp tạm: " + ec.message());
        }
        committed_ = true;
    }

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

} // namespace parking::infra

#endif // PARKING_INFRA_ATOMIC_FILE_WRITER_H
