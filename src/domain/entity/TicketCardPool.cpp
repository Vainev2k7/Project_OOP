#include "domain/entity/TicketCardPool.h"

#include "domain/common/DomainError.h"

namespace parking {

TicketCardPool::TicketCardPool(const std::vector<std::string>& codes) {
    if (codes.empty()) throw DomainError("Kho thẻ lượt không được rỗng");
    std::map<std::string, TicketCardState> states;
    for (const std::string& code : codes) {
        if (code.empty()) throw DomainError("Mã thẻ lượt không được rỗng");
        if (!states.emplace(code, TicketCardState::Available).second) {
            throw DomainError("Mã thẻ lượt bị trùng: " + code);
        }
    }
    order_ = codes;
    states_ = std::move(states);
}

std::string TicketCardPool::acquire() {
    for (const std::string& code : order_) {
        TicketCardState& state = states_.at(code);
        if (state == TicketCardState::Available) {
            state = TicketCardState::InUse;
            return code;
        }
    }
    throw DomainError("Đã hết thẻ lượt");
}

void TicketCardPool::acquireSpecific(const std::string& code) {
    if (stateOf(code) != TicketCardState::Available) {
        throw DomainError("Thẻ lượt không ở trạng thái sẵn sàng: " + code);
    }
    states_.at(code) = TicketCardState::InUse;
}

void TicketCardPool::release(const std::string& code) {
    if (stateOf(code) != TicketCardState::InUse) {
        throw DomainError("Thẻ lượt không đang được dùng: " + code);
    }
    states_.at(code) = TicketCardState::Available;
}

void TicketCardPool::invalidate(const std::string& code) {
    if (stateOf(code) == TicketCardState::Invalidated) {
        throw DomainError("Thẻ lượt đã bị vô hiệu: " + code);
    }
    states_.at(code) = TicketCardState::Invalidated;
}

TicketCardState TicketCardPool::stateOf(const std::string& code) const {
    const auto it = states_.find(code);
    if (it == states_.end()) throw DomainError("Mã thẻ lượt không tồn tại: " + code);
    return it->second;
}

bool TicketCardPool::contains(const std::string& code) const noexcept {
    return states_.find(code) != states_.end();
}

std::size_t TicketCardPool::availableCount() const noexcept {
    std::size_t count = 0;
    for (const auto& entry : states_) {
        if (entry.second == TicketCardState::Available) ++count;
    }
    return count;
}

std::vector<std::pair<std::string, TicketCardState>> TicketCardPool::states() const {
    std::vector<std::pair<std::string, TicketCardState>> result;
    result.reserve(order_.size());
    for (const std::string& code : order_) result.emplace_back(code, states_.at(code));
    return result;
}

}  // namespace parking
