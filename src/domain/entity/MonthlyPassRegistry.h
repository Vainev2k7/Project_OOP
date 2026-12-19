#ifndef PARKING_DOMAIN_MONTHLYPASSREGISTRY_H
#define PARKING_DOMAIN_MONTHLYPASSREGISTRY_H

#include <cstddef>
#include <map>
#include <memory>
#include <string>

#include "domain/entity/MonthlyPass.h"

namespace parking {

// CAM KẾT: sở hữu mọi MonthlyPass (unique_ptr -> địa chỉ ổn định, MonthlyPassPricingPolicy có thể
// giữ const MonthlyPass&). Thẻ bị khóa KHÔNG bị xóa. Mã thẻ đã cấp không bao giờ được cấp lại.
// Mỗi biển số có tối đa một thẻ Active còn hạn tại mọi thời điểm. Thao tác lỗi ném DomainError
// và không đổi gì.
class MonthlyPassRegistry {
public:
    MonthlyPassRegistry() = default;

    const MonthlyPass& registerPass(const std::string& plate, DateTime now);  // ném nếu đã có thẻ còn hạn
    const MonthlyPass& renewPass(const std::string& code, DateTime now);      // ném nếu không có/đã khóa
    // Khóa thẻ cũ + cấp thẻ mới (mã mới, giữ nguyên hạn) trong MỘT bước; trả thẻ mới.
    // Ném nếu thẻ không có, đã khóa hoặc đã hết hạn.
    const MonthlyPass& reportLost(const std::string& code, DateTime now);

    const MonthlyPass* find(const std::string& code) const;
    const MonthlyPass* findValidByPlate(const std::string& plate, DateTime now) const;
    std::size_t size() const { return passes_.size(); }

private:
    std::string nextCode() const;

    std::map<std::string, std::unique_ptr<MonthlyPass>> passes_;  // khóa = mã (không bao giờ xóa)
    int nextSeq_ = 1;
};

}  // namespace parking

#endif
