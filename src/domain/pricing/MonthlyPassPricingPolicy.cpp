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
        // Thẻ đã khóa (báo mất) không còn miễn tiền (D3 §1.3).
        if (pass_.isActive() && pass_.covers(ctx.exitTime)) {
            return Money{ 0 };
        }
        return ctx.fee.ticketFeeFor(VehicleType::Motorbike);
    }

}  // namespace parking