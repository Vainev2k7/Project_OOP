#include "domain/entity/HoldRegistry.h"
#include "domain/common/DomainError.h"

#include <utility>

namespace parking {

SecurityHold* HoldRegistry::findActive(SessionId sessionId) const noexcept {
    for (const auto& hold : holds_) {
        if (hold->sessionId() == sessionId && hold->isActive()) return hold.get();
    }
    return nullptr;
}

HoldId HoldRegistry::placeHold(SessionId sessionId, const std::string& reason,
                               const std::string& createdBy, const DateTime& createdAt) {
    if (hasActiveHold(sessionId)) throw DomainError("HoldRegistry: lượt gửi đã có lệnh tạm giữ đang hiệu lực");
    // Constructor của SecurityHold tự kiểm tra lý do, người lập... và ném TRƯỚC khi sổ bị đụng vào.
    auto hold = std::make_unique<SecurityHold>(nextHoldId_, sessionId, reason, createdBy, createdAt);
    holds_.push_back(std::move(hold));
    return nextHoldId_++;   // tăng sau cùng: thất bại thì không tiêu hao số hiệu
}

void HoldRegistry::liftHold(SessionId sessionId, const std::string& liftedBy,
                            const std::string& liftNote, const DateTime& liftedAt) {
    SecurityHold* hold = findActive(sessionId);
    if (!hold) throw DomainError("HoldRegistry: không có lệnh tạm giữ đang hiệu lực để gỡ");
    hold->lift(liftedBy, liftNote, liftedAt);   // quy tắc gỡ thuộc về SecurityHold
}

std::vector<const SecurityHold*> HoldRegistry::activeHolds() const {
    std::vector<const SecurityHold*> result;
    for (const auto& hold : holds_) {
        if (hold->isActive()) result.push_back(hold.get());
    }
    return result;
}

std::vector<const SecurityHold*> HoldRegistry::historyOf(SessionId sessionId) const {
    std::vector<const SecurityHold*> result;
    for (const auto& hold : holds_) {
        if (hold->sessionId() == sessionId) result.push_back(hold.get());
    }
    return result;
}

std::vector<const SecurityHold*> HoldRegistry::allHolds() const {
    std::vector<const SecurityHold*> result;
    result.reserve(holds_.size());
    for (const auto& hold : holds_) result.push_back(hold.get());
    return result;
}

void HoldRegistry::restoreHold(std::unique_ptr<SecurityHold> hold) {
    if (!hold) throw DomainError("HoldRegistry: lệnh nạp lại rỗng");
    for (const auto& existing : holds_) {
        if (existing->holdId() == hold->holdId())
            throw DomainError("HoldRegistry: trùng mã lệnh khi nạp lại");
    }
    if (hold->isActive() && hasActiveHold(hold->sessionId()))
        throw DomainError("HoldRegistry: lượt gửi đã có lệnh tạm giữ đang hiệu lực");
    const HoldId restoredId = hold->holdId();
    holds_.push_back(std::move(hold));
    if (restoredId >= nextHoldId_) nextHoldId_ = restoredId + 1;   // số hiệu sau không trùng số đã nạp
}

}  // namespace parking