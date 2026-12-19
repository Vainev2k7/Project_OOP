#include "domain/common/DomainError.h"

namespace parking {

DomainError::DomainError(const std::string& message) : std::runtime_error(message) {}

}  // namespace parking
