#include "domain/pricing/TicketPricingPolicy.h"

namespace parking {

    std::string TicketPricingPolicy::key() const {
        return "ticket";
    }

    Money TicketPricingPolicy::baseFee(const PricingContext& ctx) const {
        return ctx.fee.ticketFeeFor(ctx.vehicleType);
    }

}  // namespace parking