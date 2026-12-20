#ifndef PARKING_DOMAIN_SECURITYHOLD_H
#define PARKING_DOMAIN_SECURITYHOLD_H

#include "domain/common/Types.h"
#include "domain/value/DateTime.h"

#include <optional>
#include <string>

namespace parking
{

    // Thông tin gỡ lệnh. Chỉ tồn tại khi lệnh đã được gỡ; bên ngoài chỉ nhận const LiftInfo&.
    struct LiftInfo
    {
        std::string liftedBy;
        std::string liftNote;
        DateTime liftedAt;
    };

    class SecurityHold
    {
        // CAM KẾT:
        // - holdId_ >= 1, sessionId_ >= 1; reason_ và createdBy_ không rỗng sau khi cắt khoảng trắng.
        // - Chỉ chuyển một chiều Active -> Lifted qua lift(); không có setter.
        // - Khi Lifted: liftedAt >= createdAt_, liftedBy và liftNote không rỗng (Lifted <=> có LiftInfo).
        // - lift() lỗi thì trạng thái giữ nguyên (strong guarantee).
        // - Entity: không copy; chỉ liên kết lượt gửi qua SessionId.
    public:
        SecurityHold(HoldId holdId, SessionId sessionId, const std::string &reason,
                     const std::string &createdBy, const DateTime &createdAt);
        SecurityHold(const SecurityHold &) = delete;
        SecurityHold &operator=(const SecurityHold &) = delete;

        HoldId holdId() const noexcept { return holdId_; }
        SessionId sessionId() const noexcept { return sessionId_; }
        const std::string &reason() const noexcept { return reason_; }
        const std::string &createdBy() const noexcept { return createdBy_; }
        const DateTime &createdAt() const noexcept { return createdAt_; }

        HoldStatus status() const noexcept { return liftInfo_ ? HoldStatus::Lifted : HoldStatus::Active; }
        bool isActive() const noexcept { return !liftInfo_; }
        const LiftInfo &liftInfo() const; // ném DomainError nếu lệnh chưa được gỡ

        void lift(const std::string &liftedBy, const std::string &liftNote, const DateTime &liftedAt);

    private:
        HoldId holdId_;
        SessionId sessionId_;
        std::string reason_;
        std::string createdBy_;
        DateTime createdAt_;
        std::optional<LiftInfo> liftInfo_; // rỗng = Active; có giá trị = Lifted (một nguồn sự thật)
    };

} // namespace parking

#endif // PARKING_DOMAIN_SECURITYHOLD_H