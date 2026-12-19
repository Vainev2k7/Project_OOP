#ifndef PARKING_INFRA_CONSOLENOTIFIER_H
#define PARKING_INFRA_CONSOLENOTIFIER_H

#include <ostream>
#include <string>

#include "domain/port/INotifier.h"

namespace parking::infra {

// Bản thật của INotifier: in cảnh báo ra luồng cho trước (không sở hữu luồng).
class ConsoleNotifier final : public INotifier {
public:
    explicit ConsoleNotifier(std::ostream& out) : out_(out) {}
    void notify(const std::string& message) override { out_ << "[CẢNH BÁO] " << message << '\n'; }

private:
    std::ostream& out_;
};

}  // namespace parking::infra

#endif
