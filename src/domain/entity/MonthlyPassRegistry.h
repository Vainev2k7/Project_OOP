#ifndef PARKING_DOMAIN_MONTHLYPASSREGISTRY_H
#define PARKING_DOMAIN_MONTHLYPASSREGISTRY_H

#include <cstddef>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "domain/entity/MonthlyPass.h"

namespace parking {

// CAM KẾT: sở hữu mọi MonthlyPass (unique_ptr -> địa chỉ ổn định, MonthlyPassPricingPolicy có thể
// giữ const MonthlyPass&). Thẻ bị khóa KHÔNG bị xóa. Mã thẻ đã cấp không bao giờ được cấp lại.
// Mỗi biển số có tối đa một thẻ Active còn hạn tại mọi thời điểm. Thao tác lỗi ném DomainError
// và không đổi gì.
class MonthlyPassRegistry {
public:
    MonthlyPassRegistry() = default;

    // Kiểm tra điều kiện KHÔNG đổi gì (ném DomainError nếu vi phạm) để ParkingLot ghi tệp trước, đổi bộ nhớ sau.
    void checkRegistrable(const std::string& plate, DateTime now) const;
    void checkRenewable(const std::string& code, DateTime now) const;
    void checkLostReportable(const std::string& code, DateTime now) const;

    const MonthlyPass& registerPass(const std::string& plate, DateTime now);  // ném nếu đã có thẻ còn hạn
    const MonthlyPass& renewPass(const std::string& code, DateTime now);      // ném nếu không có/đã khóa
    // Khóa thẻ cũ + cấp thẻ mới (mã mới, giữ nguyên hạn) trong MỘT bước; trả thẻ mới.
    // Ném nếu thẻ không có, đã khóa hoặc đã hết hạn.
    const MonthlyPass& reportLost(const std::string& code, DateTime now);

    // Khôi phục một thẻ từ bản chụp (giữ nguyên mã/hạn/trạng thái); ném nếu mã trùng hoặc dữ liệu sai.
    void restorePass(const std::string& code, const std::string& plate, DateTime validFrom, DateTime validTo,
                     bool active);

    const MonthlyPass* find(const std::string& code) const;
    const MonthlyPass* findValidByPlate(const std::string& plate, DateTime now) const;
    std::size_t size() const { return passes_.size(); }
    // Mọi thẻ đã từng cấp (kể cả thẻ đã khóa) theo thứ tự mã; con trỏ chỉ để quan sát.
    std::vector<const MonthlyPass*> all() const;

private:
    std::string nextCode() const;

    std::map<std::string, std::unique_ptr<MonthlyPass>> passes_;  // khóa = mã (không bao giờ xóa)
    int nextSeq_ = 1;
};

}  // namespace parking

#endif
