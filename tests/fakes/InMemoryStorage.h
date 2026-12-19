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
