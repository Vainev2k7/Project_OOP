#ifndef PARKING_DOMAIN_MONTHLY_PASS_PRICING_POLICY_H
#define PARKING_DOMAIN_MONTHLY_PASS_PRICING_POLICY_H

#include "domain/pricing/IPricingPolicy.h"

namespace parking {

    class MonthlyPass;

    // CAM KẾT: Chỉ quan sát MonthlyPass do MonthlyPassRegistry sở hữu (không xóa);
    // bị hủy trước MonthlyPassRegistry theo thứ tự khai báo thành viên trong ParkingLot.
    class MonthlyPassPricingPolicy final : public IPricingPolicy {
    public:
        explicit MonthlyPassPricingPolicy(const MonthlyPass& pass);

        std::string key() const override;
        Money       baseFee(const PricingContext& ctx) const override;

    private:
        const MonthlyPass& pass_;
        // TODO: Thêm LifetimeTag cuối class nếu nhóm dùng LifetimeTrace.h
    };

}  // namespace parking

#endif  // PARKING_DOMAIN_MONTHLY_PASS_PRICING_POLICY_H