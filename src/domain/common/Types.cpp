#include "domain/common/Types.h"

namespace parking {
namespace {

bool isSpace(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

}  // namespace

std::string trimCopy(const std::string& s) {
    std::size_t first = 0;
    std::size_t last = s.size();
    while (first < last && isSpace(s[first])) ++first;
    while (last > first && isSpace(s[last - 1])) --last;
    return s.substr(first, last - first);
}

}  // namespace parking