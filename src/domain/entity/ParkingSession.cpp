#include "domain/entity/ParkingSession.h"

#include <utility>

#include "domain/common/DomainError.h"

namespace parking {

    ParkingSession::ParkingSession(SessionId                              id,
        VehicleType                            vehicleType,
        ZoneType                               zoneType,
        CardKind                               cardKind,
        std::string                            cardCode,
        std::optional<LicensePlate>            plate,
        DateTime                               entryTime,
        FeeSchedule                            feeSnapshot,
        std::unique_ptr<const IPricingPolicy>  policy)
        : id_(id),
        vehicleType_(vehicleType),
        zoneType_(zoneType),
        cardKind_(cardKind),
        cardCode_(std::move(cardCode)),
        plate_(std::move(plate)),
        entryTime_(entryTime),
        feeSnapshot_(std::move(feeSnapshot)),
        policy_(std::move(policy)),
        status_(SessionStatus::Open),
        exitTime_(std::nullopt),
        finalQuote_(std::nullopt) {
        if (id_ <= 0) {
            throw DomainError("Mã lượt gửi phải lớn hơn 0.");
        }
        if (cardCode_.empty()) {
            throw DomainError("Mã thẻ không được rỗng.");
        }
        if (!policy_) {
            throw DomainError("Lượt gửi phải có cách tính phí.");
        }

        if (vehicleType_ == VehicleType::Bicycle) {
            if (plate_.has_value()) {
                throw DomainError("Xe đạp không được có biển số.");
            }
            if (cardKind_ != CardKind::Ticket) {
                throw DomainError("Xe đạp chỉ được gửi bằng thẻ lượt.");
            }
        }
        else {
            if (!plate_.has_value()) {
                throw DomainError("Xe máy và ô tô bắt buộc phải có biển số.");
            }
        }

        if (cardKind_ == CardKind::MonthlyPass && vehicleType_ != VehicleType::Motorbike) {
            throw DomainError("Thẻ tháng chỉ áp dụng cho xe máy.");
        }

        bool zoneValid = false;
        if (vehicleType_ == VehicleType::Bicycle) {
            zoneValid = (zoneType_ == ZoneType::Bicycle);
        }
        else if (vehicleType_ == VehicleType::Motorbike) {
            zoneValid = (zoneType_ == ZoneType::Motorbike || zoneType_ == ZoneType::Car);
        }
        else if (vehicleType_ == VehicleType::Car) {
            zoneValid = (zoneType_ == ZoneType::Car);
        }
        if (!zoneValid) {
            throw DomainError("Phân khu đỗ không phù hợp với loại xe.");
        }

        if (!feeSnapshot_.isEntryAllowed(entryTime_)) {
            throw DomainError("Đã quá giờ nhận xe vào bãi.");
        }
    }

    SessionId ParkingSession::id() const { return id_; }
    VehicleType ParkingSession::vehicleType() const { return vehicleType_; }
    ZoneType ParkingSession::zoneType() const { return zoneType_; }
    CardKind ParkingSession::cardKind() const { return cardKind_; }
    const std::string& ParkingSession::cardCode() const { return cardCode_; }
    const std::optional<LicensePlate>& ParkingSession::plate() const { return plate_; }
    const DateTime& ParkingSession::entryTime() const { return entryTime_; }
    const FeeSchedule& ParkingSession::feeSnapshot() const { return feeSnapshot_; }
    std::string ParkingSession::policyKey() const { return policy_->key(); }
    SessionStatus ParkingSession::status() const { return status_; }
    bool ParkingSession::isOpen() const { return status_ == SessionStatus::Open; }
    const std::optional<DateTime>& ParkingSession::exitTime() const { return exitTime_; }
    const std::optional<ExitQuote>& ParkingSession::finalQuote() const { return finalQuote_; }

    int ParkingSession::overnightCount(const DateTime& at) const {
        if (at < entryTime_) {
            throw DomainError("Thời điểm kiểm tra không được nhỏ hơn giờ vào.");
        }
        return feeSnapshot_.countOvernights(entryTime_, at);
    }

    ExitQuote ParkingSession::quoteAt(const DateTime& at, ExitReason reason) const {
        if (status_ != SessionStatus::Open) {
            throw DomainError("Không thể báo giá cho lượt gửi đã đóng.");
        }
        if (at < entryTime_) {
            throw DomainError("Giờ ra không được nhỏ hơn giờ vào.");
        }

        if (reason == ExitReason::LostTicketCard && cardKind_ != CardKind::Ticket) {
            throw DomainError("Lý do mất thẻ lượt chỉ áp dụng cho lượt dùng thẻ lượt.");
        }

        Money base = policy_->baseFee(PricingContext{ vehicleType_, entryTime_, at, feeSnapshot_ });
        int nights = overnightCount(at);
        Money overnight = feeSnapshot_.overnightFee().times(nights);
        Money penalty = (reason == ExitReason::LostTicketCard)
            ? feeSnapshot_.lostCardPenalty()
            : Money{ 0 };

        return ExitQuote(id_, reason, at, ExitCharges{ base, nights, overnight, penalty });
    }

    void ParkingSession::close(const ExitQuote& finalQuote) {
        if (status_ != SessionStatus::Open) {
            throw DomainError("Lượt gửi đã được đóng trước đó.");
        }
        if (finalQuote.sessionId() != id_) {
            throw DomainError("Báo giá không khớp mã lượt gửi.");
        }
        if (finalQuote.quotedAt() < entryTime_) {
            throw DomainError("Giờ ra trong báo giá không được nhỏ hơn giờ vào.");
        }

        exitTime_ = finalQuote.quotedAt();
        finalQuote_ = finalQuote;
        status_ = SessionStatus::Closed;
    }

    ExitReason ParkingSession::exitReason() const {
        if (!finalQuote_.has_value()) {
            throw DomainError("Lượt gửi chưa đóng.");
        }
        return finalQuote_->reason();
    }

    void ParkingSession::restoreClosed(const ExitQuote& finalQuote) {
        close(finalQuote);
    }

}  // namespace parking