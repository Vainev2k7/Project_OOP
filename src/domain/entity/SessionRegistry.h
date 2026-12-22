#ifndef PARKING_DOMAIN_SESSION_REGISTRY_H
#define PARKING_DOMAIN_SESSION_REGISTRY_H

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "domain/common/Types.h"
#include "domain/entity/ParkingSession.h"
#include "domain/value/ExitQuote.h"
#include "domain/value/LicensePlate.h"

namespace parking {

    // Cam kết (P1):
    // - SessionId duy nhất toàn lịch sử, nextId_ tăng dần và luôn lớn hơn mọi id đã có;
    // - Các lượt Open không trùng biển số chuẩn hóa và không trùng (CardKind, cardCode);
    // - Lượt Closed không bị xóa khỏi sessions_ và không bị sửa;
    // - Hai chỉ mục mở chỉ giữ SessionId, không giữ con trỏ thô tới ParkingSession.
    // Rule of Zero: thành viên unique_ptr tự chặn copy.
    class SessionRegistry {
    public:
        SessionId nextId() const;

        void addOpen(std::unique_ptr<ParkingSession> session);
        void addRestored(std::unique_ptr<ParkingSession> session);
        void close(SessionId id, const ExitQuote& finalQuote);

        bool                               isOpen(SessionId id) const;
        const ParkingSession* findById(SessionId id) const;
        const ParkingSession* findOpenByPlate(const LicensePlate& plate) const;
        const ParkingSession* findOpenByCard(CardKind kind, const std::string& cardCode) const;
        std::vector<const ParkingSession*> openSessions() const;
        std::vector<const ParkingSession*> allSessions() const;
        std::size_t                        openCountInZone(ZoneType zone) const;

    private:
        ParkingSession* findMutableById(SessionId id);

        SessionId                                               nextId_{ 1 };
        std::vector<std::unique_ptr<ParkingSession>>            sessions_;
        std::map<std::string, SessionId>                        openByPlate_;
        std::map<std::pair<CardKind, std::string>, SessionId>   openByCard_;
    };

}  // namespace parking

#endif  // PARKING_DOMAIN_SESSION_REGISTRY_H