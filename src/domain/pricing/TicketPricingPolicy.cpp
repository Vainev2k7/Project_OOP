#include "domain/pricing/TicketPricingPolicy.h"

namespace parking {

    std::string TicketPricingPolicy::key() const {
        return "ticket";
    }

    Money TicketPricingPolicy::baseFee(const PricingContext& ctx) const {
        // Đối chiếu lại FeeSchedule.h của Quý khi merge: ticketFeeFor hay ticketPrice
        return ctx.fee.ticketFeeFor(ctx.vehicleType);
    }

}  // namespace parking