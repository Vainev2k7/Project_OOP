#include "domain/entity/TicketCardPool.h"

#include "domain/common/DomainError.h"

namespace parking {

TicketCardPool::TicketCardPool(const std::vector<std::string>& codes) {
    if (codes.empty()) throw DomainError("Kho thẻ lượt không được rỗng");
    for (const std::string& c : codes) {
        if (c.empty()) throw DomainError("Mã thẻ lượt không được rỗng");
        if (!states_.emplace(c, CardState::Available).second)
            throw DomainError("Mã thẻ lượt bị trùng: " + c);
        order_.push_back(c);
    }
}

std::map<std::string, CardState>::iterator TicketCardPool::mustFind(const std::string& code) {
    auto it = states_.find(code);
    if (it == states_.end()) throw DomainError("Mã thẻ lượt không thuộc kho: " + code);
    return it;
}

std::string TicketCardPool::acquire() {
    for (const std::string& c : order_) {
        auto it = states_.find(c);
        if (it->second == CardState::Available) {
            it->second = CardState::InUse;
            return c;
        }
    }
    throw DomainError("Đã hết thẻ lượt sẵn dùng");
}

void TicketCardPool::acquireSpecific(const std::string& code) {
    auto it = mustFind(code);
    if (it->second != CardState::Available) throw DomainError("Thẻ lượt không sẵn dùng: " + code);
    it->second = CardState::InUse;
}

void TicketCardPool::release(const std::string& code) {
    auto it = mustFind(code);
    if (it->second != CardState::InUse) throw DomainError("Thẻ lượt không ở trạng thái đang dùng: " + code);
    it->second = CardState::Available;
}

void TicketCardPool::invalidate(const std::string& code) {
    auto it = mustFind(code);
    if (it->second == CardState::Invalidated) throw DomainError("Thẻ lượt đã bị vô hiệu: " + code);
    it->second = CardState::Invalidated;
}

void TicketCardPool::restoreStates(const std::vector<std::pair<std::string, CardState>>& states) {
    if (states.size() != states_.size()) throw DomainError("Bản chụp kho thẻ lượt không khớp số mã của kho");
    std::map<std::string, CardState> next;
    for (const auto& kv : states) {
        if (!contains(kv.first)) throw DomainError("Mã thẻ lượt không thuộc kho: " + kv.first);
        if (!next.emplace(kv.first, kv.second).second) throw DomainError("Mã thẻ lượt bị trùng trong bản chụp: " + kv.first);
    }
    states_ = std::move(next);
}

std::vector<std::pair<std::string, CardState>> TicketCardPool::states() const {
    std::vector<std::pair<std::string, CardState>> out;
    out.reserve(order_.size());
    for (const std::string& c : order_) out.emplace_back(c, states_.at(c));
    return out;
}

bool TicketCardPool::contains(const std::string& code) const { return states_.count(code) != 0; }

CardState TicketCardPool::stateOf(const std::string& code) const {
    auto it = states_.find(code);
    if (it == states_.end()) throw DomainError("Mã thẻ lượt không thuộc kho: " + code);
    return it->second;
}

std::size_t TicketCardPool::count(CardState s) const {
    std::size_t n = 0;
    for (const auto& kv : states_)
        if (kv.second == s) ++n;
    return n;
}

}  // namespace parking
