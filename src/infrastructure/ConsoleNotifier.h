#ifndef PARKING_INFRA_CONSOLE_NOTIFIER_H
#define PARKING_INFRA_CONSOLE_NOTIFIER_H

#include <ostream>
#include "domain/port/INotifier.h"

namespace parking { namespace infra {

// In "[THÔNG BÁO] <khu> | Sắp đầy / Đã đầy / Có chỗ trở lại | còn N chỗ | <giờ>" và ghi nhật ký.
class ConsoleNotifier final : public INotifier {
public:
    explicit ConsoleNotifier(std::ostream& out);
    void notify(const OccupancyAlert& alert) override;

private:
    std::ostream& out_;
};

}}  // namespace parking::infra

#endif  // PARKING_INFRA_CONSOLE_NOTIFIER_H
