#ifndef PARKING_DOMAIN_I_PRICING_POLICY_H
#define PARKING_DOMAIN_I_PRICING_POLICY_H

#include <string>

#include "domain/common/Types.h"
#include "domain/value/DateTime.h"
#include "domain/value/FeeSchedule.h"
#include "domain/value/Money.h"

namespace parking {

    struct PricingContext {
        VehicleType        vehicleType;
        DateTime           entryTime;
        DateTime           exitTime;
        const FeeSchedule& fee;  // bản sao biểu phí lúc vào của chính lượt gửi
    };

    class IPricingPolicy {
    public:
        virtual ~IPricingPolicy() = default;
        virtual std::string key() const = 0;                          // "ticket", "monthly_pass", ...
        virtual Money       baseFee(const PricingContext& ctx) const = 0;
    };

}  // namespace parking

#endif  // PARKING_DOMAIN_I_PRICING_POLICY_H