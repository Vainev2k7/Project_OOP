#include "domain/entity/SessionRegistry.h"

#include <utility>

#include "domain/common/DomainError.h"

namespace parking {

    SessionId SessionRegistry::nextId() const {
        return nextId_;
    }

    void SessionRegistry::addOpen(std::unique_ptr<ParkingSession> session) {
        if (!session) {
            throw DomainError("Lượt gửi không được rỗng.");
        }
        if (!session->isOpen()) {
            throw DomainError("Lượt gửi mới thêm phải ở trạng thái đang mở.");
        }
        if (session->id() != nextId_) {
            throw DomainError("Mã lượt gửi không khớp với mã kế tiếp của sổ.");
        }

        const SessionId id = session->id();
        const auto cardKey = std::make_pair(session->cardKind(), session->cardCode());
        if (openByCard_.find(cardKey) != openByCard_.end()) {
            throw DomainError("Mã thẻ này đang có lượt gửi mở.");
        }

        const bool hasPlate = session->plate().has_value();
        std::string plateKey;
        if (hasPlate) {
            // TODO(merge): đối chiếu tên hàm trả chuỗi chuẩn hóa trong LicensePlate.h của Quý (str / value / normalized)
            plateKey = session->plate()->str();
            if (openByPlate_.find(plateKey) != openByPlate_.end()) {
                throw DomainError("Biển số này đang có lượt gửi mở trong bãi.");
            }
        }

        // Lưu trước key và id vì sau std::move thì session trở thành nullptr.
        sessions_.push_back(std::move(session));
        openByCard_.emplace(cardKey, id);
        if (hasPlate) {
            openByPlate_.emplace(plateKey, id);
        }
        ++nextId_;
    }

    void SessionRegistry::addRestored(std::unique_ptr<ParkingSession> session) {
        if (!session) {
            throw DomainError("Lượt gửi khôi phục không được rỗng.");
        }

        const SessionId id = session->id();
        if (findById(id) != nullptr) {
            throw DomainError("Mã lượt gửi bị trùng khi khôi phục.");
        }

        const bool open = session->isOpen();
        std::pair<CardKind, std::string> cardKey;
        bool hasPlate = false;
        std::string plateKey;

        if (open) {
            cardKey = std::make_pair(session->cardKind(), session->cardCode());
            if (openByCard_.find(cardKey) != openByCard_.end()) {
                throw DomainError("Mã thẻ đang mở bị trùng khi khôi phục.");
            }
            hasPlate = session->plate().has_value();
            if (hasPlate) {
                // TODO(merge): đối chiếu tên hàm trả chuỗi chuẩn hóa trong LicensePlate.h của Quý (str / value / normalized)
                plateKey = session->plate()->str();
                if (openByPlate_.find(plateKey) != openByPlate_.end()) {
                    throw DomainError("Biển số đang mở bị trùng khi khôi phục.");
                }
            }
        }

        sessions_.push_back(std::move(session));
        if (open) {
            openByCard_.emplace(cardKey, id);
            if (hasPlate) {
                openByPlate_.emplace(plateKey, id);
            }
        }
        if (id >= nextId_) {
            nextId_ = id + 1;
        }
    }

    void SessionRegistry::close(SessionId id, const ExitQuote& finalQuote) {
        ParkingSession* session = findMutableById(id);
        if (session == nullptr) {
            throw DomainError("Không tìm thấy lượt gửi cần đóng.");
        }

        // Đóng trước; nếu ném lỗi thì 2 chỉ mục mở vẫn còn nguyên.
        session->close(finalQuote);

        openByCard_.erase(std::make_pair(session->cardKind(), session->cardCode()));
        if (session->plate().has_value()) {
            // TODO(merge): đối chiếu tên hàm trả chuỗi chuẩn hóa trong LicensePlate.h của Quý (str / value / normalized)
            openByPlate_.erase(session->plate()->str());
        }
    }

    bool SessionRegistry::isOpen(SessionId id) const {
        const ParkingSession* session = findById(id);
        return session != nullptr && session->isOpen();
    }

    const ParkingSession* SessionRegistry::findById(SessionId id) const {
        for (const auto& session : sessions_) {
            if (session->id() == id) {
                return session.get();
            }
        }
        return nullptr;
    }

    const ParkingSession* SessionRegistry::findOpenByPlate(const LicensePlate& plate) const {
        // TODO(merge): đối chiếu tên hàm trả chuỗi chuẩn hóa trong LicensePlate.h của Quý (str / value / normalized)
        const auto it = openByPlate_.find(plate.str());
        if (it == openByPlate_.end()) {
            return nullptr;
        }
        return findById(it->second);
    }

    const ParkingSession* SessionRegistry::findOpenByCard(CardKind kind, const std::string& cardCode) const {
        const auto it = openByCard_.find(std::make_pair(kind, cardCode));
        if (it == openByCard_.end()) {
            return nullptr;
        }
        return findById(it->second);
    }

    std::vector<const ParkingSession*> SessionRegistry::openSessions() const {
        std::vector<const ParkingSession*> result;
        for (const auto& session : sessions_) {
            if (session->isOpen()) {
                result.push_back(session.get());
            }
        }
        return result;
    }

    std::vector<const ParkingSession*> SessionRegistry::allSessions() const {
        std::vector<const ParkingSession*> result;
        result.reserve(sessions_.size());
        for (const auto& session : sessions_) {
            result.push_back(session.get());
        }
        return result;
    }

    std::size_t SessionRegistry::openCountInZone(ZoneType zone) const {
        std::size_t count = 0;
        for (const auto& session : sessions_) {
            if (session->isOpen() && session->zoneType() == zone) {
                ++count;
            }
        }
        return count;
    }

    ParkingSession* SessionRegistry::findMutableById(SessionId id) {
        for (auto& session : sessions_) {
            if (session->id() == id) {
                return session.get();
            }
        }
        return nullptr;
    }

}  // namespace parking