#ifndef PARKING_FAKE_RECORDINGNOTIFIER_H
#define PARKING_FAKE_RECORDINGNOTIFIER_H

#include <vector>

#include "domain/port/INotifier.h"

namespace parking::fake {

// Ghi lại mọi cảnh báo để test đếm/đối chiếu.
class RecordingNotifier final : public INotifier {
public:
    std::vector<OccupancyAlert> alerts;
    void notify(const OccupancyAlert& alert) override { alerts.push_back(alert); }
};

}  // namespace parking::fake

#endif
