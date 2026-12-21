#ifndef PARKING_DOMAIN_HOLDREGISTRY_H
#define PARKING_DOMAIN_HOLDREGISTRY_H

#include "domain/common/Types.h"
#include "domain/entity/SecurityHold.h"
#include "domain/value/DateTime.h"

#include <memory>
#include <string>
#include <vector>

namespace parking {

class HoldRegistry {
    // CAM KẾT:
    // - Mỗi SessionId có tối đa MỘT lệnh Active.
    // - holdId cấp tăng dần, duy nhất; lập lệnh thất bại không tiêu hao số hiệu.
    // - Lệnh đã gỡ vẫn ở lại trong sổ làm lịch sử; sổ sở hữu độc quyền mọi SecurityHold.
    // - Bên ngoài chỉ quan sát qua const SecurityHold*; không kiểm tra lượt Open (việc của ParkingLot).
public:
    HoldRegistry() = default;
    HoldRegistry(const HoldRegistry&) = delete;              // entity: xoá copy tường minh
    HoldRegistry& operator=(const HoldRegistry&) = delete;
    HoldRegistry(HoldRegistry&&) = default;  // nạp bản chụp: thay nguyên khối
    HoldRegistry& operator=(HoldRegistry&&) = default;

    HoldId placeHold(SessionId sessionId, const std::string& reason,
                     const std::string& createdBy, const DateTime& createdAt);
    void liftHold(SessionId sessionId, const std::string& liftedBy,
                  const std::string& liftNote, const DateTime& liftedAt);

    bool hasActiveHold(SessionId sessionId) const noexcept { return findActive(sessionId) != nullptr; }
    const SecurityHold* activeHoldOf(SessionId sessionId) const noexcept { return findActive(sessionId); }
    std::vector<const SecurityHold*> activeHolds() const;                 // mọi lệnh đang Active
    std::vector<const SecurityHold*> historyOf(SessionId sessionId) const; // mọi lệnh của 1 lượt, theo thứ tự lập
    std::vector<const SecurityHold*> allHolds() const;                     // cho snapshot (MC2)

    // Nạp lại một lệnh từ snapshot. Sổ nhận quyền sở hữu.
    void restoreHold(std::unique_ptr<SecurityHold> hold);

private:
    // Một chỗ duy nhất chứa vòng lặp tìm lệnh Active. Trả con trỏ sửa được chỉ để liftHold dùng nội bộ;
    // ra ngoài luôn đi qua activeHoldOf (const SecurityHold*).
    SecurityHold* findActive(SessionId sessionId) const noexcept;

    std::vector<std::unique_ptr<SecurityHold>> holds_;   // unique_ptr: địa chỉ lệnh không đổi khi vector lớn lên
    HoldId nextHoldId_ = 1;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_HOLDREGISTRY_H