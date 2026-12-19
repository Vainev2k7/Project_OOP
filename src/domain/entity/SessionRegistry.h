#ifndef PARKING_DOMAIN_SESSION_REGISTRY_H
#define PARKING_DOMAIN_SESSION_REGISTRY_H

#include "domain/value/DateTime.h"
#include "domain/common/Types.h"

#include <memory>
#include <optional>
#include <stdexcept>
#include <vector>

namespace parking {

// Stub toi gian cua ParkingSession & SessionRegistry de YC3 bien dich & chay test doc lap
class ParkingSession {
public:
    ParkingSession(SessionId id, ZoneType actualZone, const DateTime& entryTime)
        : id_(id), actualZone_(actualZone), entryTime_(entryTime) {}

    SessionId id() const { return id_; }
    ZoneType actualZone() const { return actualZone_; }
    const DateTime& entryTime() const { return entryTime_; }
    bool isOpen() const { return !exitTime_.has_value(); }

    const DateTime& exitTime() const {
        if (!exitTime_.has_value()) {
            throw std::logic_error("ParkingSession: luot chua dong");
        }
        return *exitTime_;
    }

    ExitReason exitReason() const {
        if (!exitReason_.has_value()) {
            throw std::logic_error("ParkingSession: luot chua dong");
        }
        return *exitReason_; // Tương đương với exitReason_.value();
    }

    void close(const DateTime& at, ExitReason reason) {
        if (!isOpen() || at < entryTime_) {
            throw std::invalid_argument("ParkingSession::close: khong hop le");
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

class SessionRegistry {
public:
    ParkingSession& addSession(std::unique_ptr<ParkingSession> session) {
        sessions_.push_back(std::move(session));
        return *sessions_.back();
    }

    const std::vector<std::unique_ptr<ParkingSession>>& allSessions() const {
        return sessions_;
    }

private:
    std::vector<std::unique_ptr<ParkingSession>> sessions_;
};

} 

#endif 
