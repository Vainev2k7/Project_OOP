#ifndef PARKING_DOMAIN_ENTITY_SESSION_REGISTRY_H
#define PARKING_DOMAIN_ENTITY_SESSION_REGISTRY_H

#include "domain/common/DomainError.h"
#include "domain/common/Types.h"
#include "domain/value/DateTime.h"

#include <memory>
#include <optional>
#include <utility>
#include <vector>

namespace parking {

// TẠM THỜI (placeholder) để khung domain_core biên dịch độc lập không phụ thuộc tests/.
// Huy thay bằng ParkingSession & SessionRegistry đầy đủ khi merge nhánh cá nhân.
// CAM KẾT: Entity không cho copy (= delete); thời điểm đóng lượt >= thời điểm vào.
class ParkingSession {
public:
    ParkingSession(SessionId id, ZoneType actualZone, const DateTime& entryTime)
        : id_(id), actualZone_(actualZone), entryTime_(entryTime) {
        if (id_ <= 0) {
            throw DomainError("ParkingSession: SessionId phải lớn hơn 0");
        }
    }

    ParkingSession(const ParkingSession&) = delete;
    ParkingSession& operator=(const ParkingSession&) = delete;
    ParkingSession(ParkingSession&&) = default;
    ParkingSession& operator=(ParkingSession&&) = default;

    SessionId id() const { return id_; }
    ZoneType actualZone() const { return actualZone_; }
    const DateTime& entryTime() const { return entryTime_; }
    bool isOpen() const { return !exitTime_.has_value(); }

    const DateTime& exitTime() const {
        if (!exitTime_.has_value()) {
            throw DomainError("ParkingSession: lượt gửi chưa đóng");
        }
        return *exitTime_;
    }

    ExitReason exitReason() const {
        if (!exitReason_.has_value()) {
            throw DomainError("ParkingSession: lượt gửi chưa đóng");
        }
        return *exitReason_;
    }

    void close(const DateTime& at, ExitReason reason) {
        if (!isOpen() || at < entryTime_) {
            throw DomainError("ParkingSession::close: thời điểm đóng lượt không hợp lệ");
        }
        exitTime_ = at;
        exitReason_ = reason;
    }

private:
    SessionId id_;
    ZoneType actualZone_;
    DateTime entryTime_;
    std::optional<DateTime> exitTime_;
    std::optional<ExitReason> exitReason_;
};

// CAM KẾT: Sở hữu duy nhất mọi ParkingSession bằng std::unique_ptr; không cho copy (= delete).
class SessionRegistry {
public:
    SessionRegistry() = default;
    SessionRegistry(const SessionRegistry&) = delete;
    SessionRegistry& operator=(const SessionRegistry&) = delete;
    SessionRegistry(SessionRegistry&&) = default;
    SessionRegistry& operator=(SessionRegistry&&) = default;

    ParkingSession& addSession(std::unique_ptr<ParkingSession> session) {
        if (!session) {
            throw DomainError("SessionRegistry::addSession: session không được null");
        }
        sessions_.push_back(std::move(session));
        return *sessions_.back();
    }

    const std::vector<std::unique_ptr<ParkingSession>>& allSessions() const {
        return sessions_;
    }

private:
    std::vector<std::unique_ptr<ParkingSession>> sessions_;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_ENTITY_SESSION_REGISTRY_H
