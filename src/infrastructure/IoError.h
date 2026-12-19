#ifndef PARKING_INFRA_IOERROR_H
#define PARKING_INFRA_IOERROR_H

#include <stdexcept>
#include <string>

namespace parking::infra {

// Lỗi I/O (mở/ghi/đổi tên tệp thất bại). Không phải lỗi nghiệp vụ.
class IoError : public std::runtime_error {
public:
    explicit IoError(const std::string& message) : std::runtime_error(message) {}
};

}  // namespace parking::infra

#endif
