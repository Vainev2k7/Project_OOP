#ifndef PARKING_TESTS_FAILING_NOTIFIER_H
#define PARKING_TESTS_FAILING_NOTIFIER_H

#include <stdexcept>
#include "domain/port/INotifier.h"

namespace parking { namespace fake {

// Fake luôn ném lỗi, để chứng minh lỗi thông báo không làm hỏng nghiệp vụ.
class FailingNotifier final : public INotifier {
public:
    void notify(const OccupancyAlert& /*alert*/) override {
        ++calls_;
        throw std::runtime_error("FailingNotifier: giả lập lỗi thông báo");
    }
    int callCount() const noexcept { return calls_; }

private:
    int calls_ = 0;
};

}}  // namespace parking::fake

#endif  // PARKING_TESTS_FAILING_NOTIFIER_H
