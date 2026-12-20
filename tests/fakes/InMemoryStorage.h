#ifndef PARKING_TESTS_FAKES_IN_MEMORY_STORAGE_H
#define PARKING_TESTS_FAKES_IN_MEMORY_STORAGE_H

#include "domain/common/DomainError.h"
#include "domain/port/IStorage.h"
#include "infrastructure/IoError.h"

#include <optional>
#include <string>
#include <vector>

namespace parking::fake {

// CAM KẾT:
// - Bản fake lưu trữ trên RAM dùng cho unit test (D4/D5).
// - Giữ đúng hợp đồng kiểm tra đầu vào như FileStorage và hỗ trợ tiêm lỗi I/O giả lập.
// - Tương thích cả failNextWrite (public, dùng bởi test_smoke) và setFailNextWrite/setFailNextSnapshotWrite.
class InMemoryStorage final : public parking::IStorage {
public:
    bool failNextWrite = false;

    void appendEvent(const std::string& eventRecord) override {
        ++appendCalls_;
        if (eventRecord.empty()) {
            throw parking::DomainError(
                "InMemoryStorage::appendEvent: bản ghi sự kiện không được rỗng");
        }
        if (eventRecord.find('\n') != std::string::npos ||
            eventRecord.find('\r') != std::string::npos) {
            throw parking::DomainError(
                "InMemoryStorage::appendEvent: bản ghi sự kiện không được chứa xuống dòng");
        }
        if (failNextWrite) {
            failNextWrite = false;
            throw parking::infra::IoError(
                "InMemoryStorage::appendEvent: lỗi ghi đĩa giả lập");
        }
        events_.push_back(eventRecord);
    }

    void saveSnapshot(const std::string& snapshotData) override {
        ++saveCalls_;
        if (failNextWrite) {
            failNextWrite = false;
            throw parking::infra::IoError(
                "InMemoryStorage::saveSnapshot: lỗi ghi đĩa giả lập");
        }
        if (failNextSnapshotWrite_) {
            failNextSnapshotWrite_ = false;
            throw parking::infra::IoError(
                "InMemoryStorage::saveSnapshot: lỗi ghi bản chụp giả lập");
        }
        snapshot_ = snapshotData;
    }

    std::optional<std::string> loadSnapshot() const override {
        ++loadCalls_;
        return snapshot_;
    }

    void setFailNextWrite(bool enable = true) { failNextWrite = enable; }
    void setFailNextSnapshotWrite(bool enable = true) { failNextSnapshotWrite_ = enable; }

    void clear() {
        events_.clear();
        snapshot_.reset();
        failNextWrite = false;
        failNextSnapshotWrite_ = false;
        appendCalls_ = 0;
        saveCalls_ = 0;
        loadCalls_ = 0;
    }

    const std::vector<std::string>& events() const { return events_; }
    const std::optional<std::string>& snapshot() const { return snapshot_; }
    int appendCallCount() const { return appendCalls_; }
    int saveCallCount() const { return saveCalls_; }
    int loadCallCount() const { return loadCalls_; }

private:
    std::vector<std::string> events_;
    std::optional<std::string> snapshot_;
    bool failNextSnapshotWrite_ = false;
    int appendCalls_ = 0;
    int saveCalls_ = 0;
    mutable int loadCalls_ = 0;
};

} // namespace parking::fake

#endif // PARKING_TESTS_FAKES_IN_MEMORY_STORAGE_H
