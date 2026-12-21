#ifndef PARKING_DOMAIN_TICKET_PRICING_POLICY_H
#define PARKING_DOMAIN_TICKET_PRICING_POLICY_H

#include "domain/pricing/IPricingPolicy.h"

namespace parking {

    class TicketPricingPolicy final : public IPricingPolicy {
    public:
        std::string key() const override;
        Money       baseFee(const PricingContext& ctx) const override;
    };

}  // namespace parking

#endif  // PARKING_DOMAIN_TICKET_PRICING_POLICY_H