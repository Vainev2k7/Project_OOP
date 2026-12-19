#ifndef PARKING_DOMAIN_DOMAIN_ERROR_H
#define PARKING_DOMAIN_DOMAIN_ERROR_H

#include <stdexcept>
#include <string>

namespace parking {

// Lỗi vi phạm quy tắc nghiệp vụ / cam kết. Đối tượng ném lỗi giữ nguyên trạng thái trước đó.
class DomainError : public std::runtime_error {
public:
    explicit DomainError(const std::string& message);
};

}  // namespace parking

#endif  // PARKING_DOMAIN_DOMAIN_ERROR_H
