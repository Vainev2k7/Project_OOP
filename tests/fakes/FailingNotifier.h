#ifndef PARKING_FAKE_FAILINGNOTIFIER_H
#define PARKING_FAKE_FAILINGNOTIFIER_H

#include <stdexcept>

#include "domain/port/INotifier.h"

namespace parking::fake {

// Luôn ném lỗi: chứng minh lỗi kênh thông báo không chặn xe vào/ra (YC4). calls đếm số lần bị gọi.
class FailingNotifier final : public INotifier {
public:
    int calls = 0;
    void notify(const OccupancyAlert&) override {
        ++calls;
        throw std::runtime_error("FailingNotifier");
    }
};

}  // namespace parking::fake

#endif
