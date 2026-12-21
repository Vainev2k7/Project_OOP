#ifndef PARKING_DOMAIN_PARKING_SESSION_H
#define PARKING_DOMAIN_PARKING_SESSION_H

#include <memory>
#include <optional>
#include <string>

#include "domain/common/Types.h"
#include "domain/pricing/IPricingPolicy.h"
#include "domain/value/DateTime.h"
#include "domain/value/ExitQuote.h"
#include "domain/value/FeeSchedule.h"
#include "domain/value/LicensePlate.h"
#include "domain/value/Money.h"

namespace parking {

    // Cam kết (P1):
    // (1) id_ > 0;
    // (2) Xe đạp <=> không biển số & chỉ thẻ lượt; xe máy/ô tô bắt buộc có biển số;
    // (3) Thẻ tháng => xe máy;
    // (4) Phân khu khớp loại xe, trừ xe máy điều tiết sang khu ô tô;
    // (5) Giờ vào hợp lệ theo giờ đóng cổng của feeSnapshot_;
    // (6) Open -> Closed một chiều, giờ ra >= giờ vào, đã đóng thì bất biến;
    // (7) policy_ != nullptr.
    // Rule of Zero: thành viên unique_ptr tự chặn copy.
    class ParkingSession {
    public:
        ParkingSession(SessionId                              id,
            VehicleType                            vehicleType,
            ZoneType                               zoneType,
            CardKind                               cardKind,
            std::string                            cardCode,
            std::optional<LicensePlate>            plate,
            DateTime                               entryTime,
            FeeSchedule                            feeSnapshot,
            std::unique_ptr<const IPricingPolicy>  policy);

        SessionId                          id() const;
        VehicleType                        vehicleType() const;
        ZoneType                           zoneType() const;
        CardKind                           cardKind() const;
        const std::string& cardCode() const;
        const std::optional<LicensePlate>& plate() const;
        const DateTime& entryTime() const;
        const FeeSchedule& feeSnapshot() const;
        std::string                        policyKey() const;
        SessionStatus                      status() const;
        bool                               isOpen() const;
        const std::optional<DateTime>& exitTime() const;
        const std::optional<ExitQuote>& finalQuote() const;
        ExitReason                         exitReason() const;  // ném nếu lượt còn mở

        int       overnightCount(const DateTime& at) const;
        ExitQuote quoteAt(const DateTime& at, ExitReason reason) const;
        void      close(const ExitQuote& finalQuote);
        void      restoreClosed(const ExitQuote& finalQuote);

    private:
        SessionId                             id_;
        VehicleType                           vehicleType_;
        ZoneType                              zoneType_;
        CardKind                              cardKind_;
        std::string                           cardCode_;
        std::optional<LicensePlate>           plate_;
        DateTime                              entryTime_;
        FeeSchedule                           feeSnapshot_;
        std::unique_ptr<const IPricingPolicy> policy_;
        SessionStatus                         status_;
        std::optional<DateTime>               exitTime_;
        std::optional<ExitQuote>              finalQuote_;
    };

}  // namespace parking

#endif  // PARKING_DOMAIN_PARKING_SESSION_H