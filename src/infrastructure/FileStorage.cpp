#include "infrastructure/FileStorage.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <utility>

#include "infrastructure/IoError.h"

namespace parking::infra {

FileStorage::FileStorage(std::string snapshotPath, std::string eventLogPath)
    : snapshotPath_(std::move(snapshotPath)), eventLogPath_(std::move(eventLogPath)) {}

void FileStorage::saveSnapshot(const std::string& data) {
    const std::string tmp = snapshotPath_ + ".tmp";
    {
        std::ofstream out(tmp, std::ios::binary | std::ios::trunc);
        if (!out) throw IoError("Không mở được tệp tạm: " + tmp);
        out << data;
        out.flush();
        if (!out) throw IoError("Ghi tệp tạm thất bại: " + tmp);
    }  // đóng tệp trước khi đổi tên
    std::error_code ec;
    std::filesystem::rename(tmp, snapshotPath_, ec);
    if (ec) {
        std::filesystem::remove(tmp, ec);
        throw IoError("Không thay được tệp snapshot: " + snapshotPath_);
    }
}

std::optional<std::string> FileStorage::loadSnapshot() {
    std::ifstream in(snapshotPath_, std::ios::binary);
    if (!in) return std::nullopt;  // chưa có tệp = lần chạy đầu
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

void FileStorage::appendEvent(const std::string& line) {
    std::ofstream out(eventLogPath_, std::ios::app);
    if (!out) throw IoError("Không mở được nhật ký sự kiện: " + eventLogPath_);
    out << line << '\n';
    if (!out) throw IoError("Ghi nhật ký sự kiện thất bại: " + eventLogPath_);
}

}  // namespace parking::infra
