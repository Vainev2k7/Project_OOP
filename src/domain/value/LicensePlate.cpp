#include "domain/value/LicensePlate.h"
#include "domain/common/DomainError.h"
#include "domain/common/Types.h"

namespace parking {
namespace {

constexpr std::size_t kMinLength = 5;
constexpr std::size_t kMaxLength = 15;

std::string normalizeAndValidate(const std::string& raw) {
    std::string s = trimCopy(raw);
    if (s.size() < kMinLength || s.size() > kMaxLength)
        throw DomainError("LicensePlate: độ dài phải trong [5, 15] sau khi cắt khoảng trắng");
    for (char& c : s) {
        if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 'a' + 'A');   // không dùng std::toupper (UB với char âm)
        const bool ok = (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '-' || c == '.';
        if (!ok) throw DomainError("LicensePlate: chỉ được gồm chữ Latin, chữ số, '-' và '.'");
    }
    return s;
}

}  // namespace

LicensePlate::LicensePlate(const std::string& raw) : normalized_(normalizeAndValidate(raw)) {}

}  // namespace parking