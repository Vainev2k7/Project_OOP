<<<<<<< HEAD
#ifndef PARKING_TESTS_FAKES_IN_MEMORY_STORAGE_H
#define PARKING_TESTS_FAKES_IN_MEMORY_STORAGE_H

#include "domain/common/DomainError.h"
#include "domain/port/IStorage.h"
#include "infra/IoError.h"

#include <optional>
#include <string>
#include <vector>

namespace parking::fake {

// CAM KẾT:
// - Bản fake lưu trữ trên RAM dùng cho unit test (D4/D5).
// - Giữ đúng hợp đồng kiểm tra đầu vào như FileStorage và hỗ trợ tiêm lỗi I/O giả lập.
class InMemoryStorage final : public parking::IStorage {
public:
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
        if (failNextWrite_) {
            failNextWrite_ = false;
            throw parking::infra::IoError(
                "InMemoryStorage::appendEvent: lỗi ghi đĩa giả lập");
        }
        events_.push_back(eventRecord);
    }

    void saveSnapshot(const std::string& snapshotData) override {
        ++saveCalls_;
        if (failNextWrite_) {
            failNextWrite_ = false;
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

    void setFailNextWrite(bool enable = true) { failNextWrite_ = enable; }
    void setFailNextSnapshotWrite(bool enable = true) { failNextSnapshotWrite_ = enable; }

    void clear() {
        events_.clear();
        snapshot_.reset();
        failNextWrite_ = false;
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
    bool failNextWrite_ = false;
    bool failNextSnapshotWrite_ = false;
    int appendCalls_ = 0;
    int saveCalls_ = 0;
    mutable int loadCalls_ = 0;
};

} // namespace parking::fake

#endif // PARKING_TESTS_FAKES_IN_MEMORY_STORAGE_H
=======
#ifndef PARKING_FAKE_INMEMORYSTORAGE_H
#define PARKING_FAKE_INMEMORYSTORAGE_H

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "domain/port/IStorage.h"

namespace parking::fake {

// Lưu trữ giả trong bộ nhớ; failNextWrite = true để giả lập lỗi ghi (test strong guarantee).
class InMemoryStorage final : public IStorage {
public:
    bool failNextWrite = false;
    std::vector<std::string> events;

    void saveSnapshot(const std::string& data) override {
        failIfRequested();
        snapshot_ = data;
    }
    std::optional<std::string> loadSnapshot() override { return snapshot_; }
    void appendEvent(const std::string& line) override {
        failIfRequested();
        events.push_back(line);
    }

private:
    void failIfRequested() {
        if (failNextWrite) {
            failNextWrite = false;
            throw std::runtime_error("InMemoryStorage: lỗi ghi giả lập");
        }
    }
    std::optional<std::string> snapshot_;
};

}  // namespace parking::fake

#endif
>>>>>>> group/main
