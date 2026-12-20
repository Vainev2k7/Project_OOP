#include "domain/entity/SecurityHold.h"
#include "domain/common/DomainError.h"

#include <utility>

namespace parking {
namespace {

// Cắt khoảng trắng; rỗng thì ném lỗi; trả chuỗi sạch để khởi tạo trường.
std::string requireText(const std::string& raw, const char* errorMessage) {
    std::string s = trimCopy(raw);
    if (s.empty()) throw DomainError(errorMessage);
    return s;
}

}  // namespace

SecurityHold::SecurityHold(HoldId holdId, SessionId sessionId, const std::string& reason,
                           const std::string& createdBy, const DateTime& createdAt)
    : holdId_(holdId),
      sessionId_(sessionId),
      reason_(requireText(reason, "SecurityHold: ly do rong")),
      createdBy_(requireText(createdBy, "SecurityHold: nguoi lap rong")),
      createdAt_(createdAt) {
    if (holdId == 0) throw DomainError("SecurityHold: ma lenh phai >= 1");
    if (sessionId == 0) throw DomainError("SecurityHold: ma luot gui phai >= 1");
}

const LiftInfo& SecurityHold::liftInfo() const {
    if (!liftInfo_) throw DomainError("SecurityHold: lenh chua duoc go");
    return *liftInfo_;
}

void SecurityHold::lift(const std::string& liftedBy, const std::string& liftNote, const DateTime& liftedAt) {
    // 1) Kiểm tra và chuẩn bị mọi thứ có thể ném, CHƯA đụng vào trạng thái.
    if (!isActive()) throw DomainError("SecurityHold: lenh da duoc go");
    if (liftedAt < createdAt_) throw DomainError("SecurityHold: thoi diem go truoc thoi diem lap");
    LiftInfo info{requireText(liftedBy, "SecurityHold: nguoi go rong"),
                  requireText(liftNote, "SecurityHold: ghi chu go rong"), liftedAt};
    // 2) Commit bằng thao tác không ném (move std::string là noexcept).
    liftInfo_.emplace(std::move(info));
}

}  // namespace parking