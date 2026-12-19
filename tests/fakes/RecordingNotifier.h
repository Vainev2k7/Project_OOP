#ifndef PARKING_TESTS_RECORDING_NOTIFIER_H
#define PARKING_TESTS_RECORDING_NOTIFIER_H

#include <vector>
#include "domain/port/INotifier.h"

namespace parking { namespace fake {

// Fake ghi lại mọi thông báo nhận được để test kiểm tra số lần và nội dung.
class RecordingNotifier final : public INotifier {
public:
    void notify(const OccupancyAlert& alert) override { alerts_.push_back(alert); }
    const std::vector<OccupancyAlert>& alerts() const noexcept { return alerts_; }

private:
    std::vector<OccupancyAlert> alerts_;
};

}}  // namespace parking::fake

#endif  // PARKING_TESTS_RECORDING_NOTIFIER_H
