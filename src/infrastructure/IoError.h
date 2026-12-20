#ifndef PARKING_INFRA_IOERROR_H
#define PARKING_INFRA_IOERROR_H

#include <stdexcept>
#include <string>

namespace parking::infra {

// CAM KẾT:
// - Ngoại lệ đại diện riêng cho mọi lỗi I/O và hệ thống tệp ở tầng Infrastructure (không phải lỗi nghiệp vụ).
class IoError : public std::runtime_error {
public:
    explicit IoError(const std::string& message) : std::runtime_error(message) {}
};

}  // namespace parking::infra

#endif  // PARKING_INFRA_IOERROR_H
