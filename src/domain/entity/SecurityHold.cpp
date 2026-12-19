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
      reason_(requireText(reason, "SecurityHold: lý do rỗng")),
      createdBy_(requireText(createdBy, "SecurityHold: người lập rỗng")),
      createdAt_(createdAt) {
    if (holdId == 0) throw DomainError("SecurityHold: mã lệnh phải >= 1");
    if (sessionId == 0) throw DomainError("SecurityHold: mã lượt gửi phải >= 1");
}

const LiftInfo& SecurityHold::liftInfo() const {
    if (!liftInfo_) throw DomainError("SecurityHold: lệnh chưa được gỡ");
    return *liftInfo_;
}

void SecurityHold::lift(const std::string& liftedBy, const std::string& liftNote, const DateTime& liftedAt) {
    // 1) Kiểm tra và chuẩn bị mọi thứ có thể ném, CHƯA đụng vào trạng thái.
    if (!isActive()) throw DomainError("SecurityHold: lệnh đã được gỡ");
    if (liftedAt < createdAt_) throw DomainError("SecurityHold: thời điểm gỡ trước thời điểm lập");
    LiftInfo info{requireText(liftedBy, "SecurityHold: người gỡ rỗng"),
                  requireText(liftNote, "SecurityHold: ghi chú gỡ rỗng"), liftedAt};
    // 2) Commit bằng thao tác không ném (move std::string là noexcept).
    liftInfo_.emplace(std::move(info));
}

}  // namespace parking