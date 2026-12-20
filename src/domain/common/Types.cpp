#include "domain/common/Types.h"

namespace parking {
namespace {

//Ham tu viet co tac dung kiem tra khoang trang o hai dau
bool isSpace(char c) noexcept {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\f' || c == '\v';
}

}  // namespace
//Ham sao chep chuoi khong sao chep 2 khoang trang o hai dau, giu nguyen chuoi.
std::string trimCopy(const std::string& s) {
    std::size_t first = 0;
    std::size_t last = s.size();
    while (first < last && isSpace(s[first])) ++first;
    while (last > first && isSpace(s[last - 1])) --last;
    return s.substr(first, last - first);
}

}  // namespace parking