#ifndef PARKING_FAKE_RECORDINGNOTIFIER_H
#define PARKING_FAKE_RECORDINGNOTIFIER_H

#include <stdexcept>
#include <string>
#include <vector>

#include "domain/port/INotifier.h"

namespace parking::fake {

// Ghi lại mọi thông báo để test đếm/đối chiếu.
class RecordingNotifier final : public INotifier {
public:
    std::vector<std::string> messages;
    void notify(const std::string& message) override { messages.push_back(message); }
};

// Luôn ném lỗi: chứng minh lỗi kênh thông báo không chặn xe vào/ra (YC4).
class FailingNotifier final : public INotifier {
public:
    void notify(const std::string&) override { throw std::runtime_error("FailingNotifier"); }
};

}  // namespace parking::fake

#endif
