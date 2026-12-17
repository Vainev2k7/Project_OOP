#ifndef PARKING_TESTS_FAKES_IN_MEMORY_STORAGE_H
#define PARKING_TESTS_FAKES_IN_MEMORY_STORAGE_H

#include "../../domain/IStorage.h"

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

namespace parking {

// Ban fake luu tru tren RAM dung cho unit test (D4/D5).
// Giu dung hop dong kiem tra dau vao nhu FileStorage va cho phep tiem loi ghi gia lap
// de kiem chung thao tac loi khong lam hong trang thai bo nho hay moc ca.
class InMemoryStorage : public IStorage {
public:
    void appendEvent(const std::string& eventRecord) override {
        ++appendCalls_;
        if (eventRecord.empty()) {
            throw std::invalid_argument(
                "InMemoryStorage::appendEvent: ban ghi su kien khong duoc rong");
        }
        if (eventRecord.find('\n') != std::string::npos ||
            eventRecord.find('\r') != std::string::npos) {
            throw std::invalid_argument(
                "InMemoryStorage::appendEvent: ban ghi su kien khong duoc chua '\\n' hoac '\\r'");
        }
        if (failNextWrite_) {
            failNextWrite_ = false;
            throw std::runtime_error(
                "InMemoryStorage::appendEvent: loi ghi dia gia lap");
        }
        events_.push_back(eventRecord);
    }

    void saveSnapshot(const std::string& snapshotData) override {
        ++saveCalls_;
        if (failNextWrite_) {
            failNextWrite_ = false;
            throw std::runtime_error(
                "InMemoryStorage::saveSnapshot: loi ghi dia gia lap");
        }
        if (failNextSnapshotWrite_) {
            failNextSnapshotWrite_ = false;
            throw std::runtime_error(
                "InMemoryStorage::saveSnapshot: loi ghi ban chup gia lap");
        }
        snapshot_ = snapshotData;
    }

    std::optional<std::string> loadSnapshot() const override {
        ++loadCalls_;
        return snapshot_;
    }

    // --- Dieu khien tiem loi trong test ---
    void setFailNextWrite(bool enable = true) {
        failNextWrite_ = enable;
    }

    void setFailNextSnapshotWrite(bool enable = true) {
        failNextSnapshotWrite_ = enable;
    }

    void clear() {
        events_.clear();
        snapshot_.reset();
        failNextWrite_ = false;
        failNextSnapshotWrite_ = false;
        appendCalls_ = 0;
        saveCalls_ = 0;
        loadCalls_ = 0;
    }

    // --- Ham quan sat de assert trong test ---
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
    // mutable chi dung de dem so lan doc trong test fake, khong doi trang thai nghiep vu
    mutable int loadCalls_ = 0;
};

} 
#endif 