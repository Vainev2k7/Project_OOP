#include "domain/pricing/MonthlyPassPricingPolicy.h"

#include "domain/entity/MonthlyPass.h"

namespace parking {

    MonthlyPassPricingPolicy::MonthlyPassPricingPolicy(const MonthlyPass& pass)
        : pass_(pass) {
    }

    std::string MonthlyPassPricingPolicy::key() const {
        return "monthly_pass";
    }

    Money MonthlyPassPricingPolicy::baseFee(const PricingContext& ctx) const {
        if (pass_.covers(ctx.exitTime)) {
            return Money{ 0 };
        }
        // Đối chiếu lại FeeSchedule.h của Quý khi merge: ticketFeeFor hay ticketPrice
        return ctx.fee.ticketFeeFor(VehicleType::Motorbike);
    }

}  // namespace parking