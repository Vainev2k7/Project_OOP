#ifndef PARKING_DOMAIN_DOMAINERROR_H
#define PARKING_DOMAIN_DOMAINERROR_H

#include <stdexcept>
#include <string>

namespace parking {

// Mọi vi phạm quy tắc nghiệp vụ ném lỗi này. Chỉ ConsoleUI được bắt và in.
class DomainError : public std::runtime_error {
public:
    explicit DomainError(const std::string& message) : std::runtime_error(message) {}
};

}  // namespace parking

#endif
