#ifndef PARKING_DOMAIN_INOTIFIER_H
#define PARKING_DOMAIN_INOTIFIER_H

#include <string>

namespace parking {

// Port: kênh thông báo (YC4 - Pho). Sẽ đổi tham số thành OccupancyAlert khi có class đó.
class INotifier {
public:
    virtual ~INotifier() = default;
    virtual void notify(const std::string& message) = 0;
};

}  // namespace parking

#endif
