#ifndef PARKING_INFRA_ATOMIC_FILE_WRITER_H
#define PARKING_INFRA_ATOMIC_FILE_WRITER_H

#include <cstdio>
#include <filesystem>
#include <stdexcept>
#include <string>
#include <utility>

namespace parking {

enum class WriteMode {
    CreateNewOnly,   // Dung cho bao cao ca (YC3): cam ghi de tep cu
    ReplaceExisting  // Dung cho snapshot (MC2): cho phep ghi de
};

// Ngoai le duy nhat cua Rule of Zero trong du an (D3 Muc 4.5):
// - Tu quan ly tai nguyen FILE* va tep tam theo RAII
// - Cam copy va move (= delete)
// - Ghi vao tep tam, chi doi ten sang tep dich khi commit()
// - Huy truoc commit() thi tu dong dong tep va xoa tep tam (noexcept)
class AtomicFileWriter {
public:
    AtomicFileWriter(std::filesystem::path targetPath, WriteMode mode)
        : targetPath_(std::move(targetPath)),
          tempPath_(targetPath_.string() + ".tmp"),
          mode_(mode),
          file_(nullptr),
          committed_(false) {
        if (targetPath_.empty()) {
            throw std::invalid_argument("AtomicFileWriter: duong dan tep dich rong");
        }

        if (mode_ == WriteMode::CreateNewOnly && std::filesystem::exists(targetPath_)) {
            throw std::runtime_error(
                "AtomicFileWriter: tep da ton tai, khong duoc ghi de: " + targetPath_.string());
        }

        if (targetPath_.has_parent_path()) {
            std::filesystem::create_directories(targetPath_.parent_path());
        }

        file_ = std::fopen(tempPath_.string().c_str(), "wb");
        if (!file_) {
            throw std::runtime_error(
                "AtomicFileWriter: khong the tao tep tam: " + tempPath_.string());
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
            throw std::logic_error("AtomicFileWriter::write: tep da dong hoac da commit");
        }
        if (!content.empty()) {
            const std::size_t written =
                std::fwrite(content.data(), 1, content.size(), file_);
            if (written != content.size()) {
                throw std::runtime_error("AtomicFileWriter::write: loi ghi du lieu vao tep tam");
            }
        }
    }

    void commit() {
        if (committed_) {
            return;
        }
        if (file_ == nullptr) {
            throw std::logic_error("AtomicFileWriter::commit: tep tam khong hop le");
        }

        const bool flushOk = (std::fflush(file_) == 0);
        const bool closeOk = (std::fclose(file_) == 0);
        file_ = nullptr;

        if (!flushOk || !closeOk) {
            throw std::runtime_error("AtomicFileWriter::commit: loi flush/dong tep tam");
        }

        if (mode_ == WriteMode::CreateNewOnly && std::filesystem::exists(targetPath_)) {
            throw std::runtime_error(
                "AtomicFileWriter::commit: tep dich da ton tai: " + targetPath_.string());
        }

        // Dam bao hoat dong nhat quan tren ca Windows va Linux/macOS
        if (mode_ == WriteMode::ReplaceExisting && std::filesystem::exists(targetPath_)) {
            std::error_code ec;
            std::filesystem::remove(targetPath_, ec);
        }

        std::filesystem::rename(tempPath_, targetPath_);
        committed_ = true;
    }

    bool isCommitted() const { return committed_; }
    const std::filesystem::path& targetPath() const { return targetPath_; }
    const std::filesystem::path& tempPath() const { return tempPath_; }

private:
    std::filesystem::path targetPath_;
    std::filesystem::path tempPath_;
    WriteMode mode_;
    std::FILE* file_;
    bool committed_;
};

} // namespace parking

#endif // PARKING_INFRA_ATOMIC_FILE_WRITER_H
