#ifndef PARKING_DOMAIN_MONTHLY_PASS_REGISTRY_H
#define PARKING_DOMAIN_MONTHLY_PASS_REGISTRY_H

#include <map>
#include <memory>
#include <string>
#include <vector>
#include "domain/entity/MonthlyPass.h"

namespace parking {

// CAM KẾT: mã đã cấp không bao giờ cấp lại, không xóa thẻ (thẻ Locked vẫn ở trong sổ, địa chỉ ổn
// định cho MonthlyPassPricingPolicy quan sát); mỗi biển số tối đa một thẻ Active còn hạn.
// Mã theo dạng "MP-0001", số tăng dần.
class MonthlyPassRegistry {
public:
    MonthlyPassRegistry() = default;

    const MonthlyPass& registerPass(const LicensePlate& plate, const DateTime& today);
                       // ném nếu biển số đã có thẻ Active còn hạn
    const MonthlyPass& renew(const std::string& code, const DateTime& today);   // ném nếu mã lạ / Locked
    const MonthlyPass& reportLost(const std::string& code, const DateTime& today);
                       // khóa thẻ cũ + tạo thẻ mới cùng plate, validTo; trả thẻ mới

    const MonthlyPass* findValidForEntry(const LicensePlate& plate, const DateTime& at) const;
    const MonthlyPass* findByCode(const std::string& code) const;   // đọc được cả thẻ Locked
    std::vector<const MonthlyPass*> all() const;

    void restore(std::unique_ptr<MonthlyPass> pass, bool locked);   // (bổ sung) nạp lại
    int  nextNumber() const noexcept;                                // (bổ sung) để lưu
    void restoreNextNumber(int next);                                // (bổ sung) nạp lại

private:
    std::string makeCode(int number) const;

    std::map<std::string, std::unique_ptr<MonthlyPass>> passes_;
    int                                                 nextNumber_ = 1;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_MONTHLY_PASS_REGISTRY_H
