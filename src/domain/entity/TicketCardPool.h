#ifndef PARKING_DOMAIN_TICKET_CARD_POOL_H
#define PARKING_DOMAIN_TICKET_CARD_POOL_H

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>
#include "domain/common/Types.h"

namespace parking {

// CAM KẾT: tập mã không rỗng, không trùng; mỗi mã đúng một trạng thái Available/InUse/Invalidated;
// Invalidated không bao giờ trở lại. acquire() cấp mã Available đầu tiên theo thứ tự ban đầu
// (tất định, để test được).
class TicketCardPool {
public:
    explicit TicketCardPool(const std::vector<std::string>& codes);   // ném nếu rỗng/trùng

    std::string acquire();                                   // ném nếu hết thẻ
    void        acquireSpecific(const std::string& code);    // (bổ sung) chỉ dùng khi nạp lại
    void        release(const std::string& code);            // InUse -> Available; ném nếu khác
    void        invalidate(const std::string& code);         // InUse/Available -> Invalidated

    TicketCardState stateOf(const std::string& code) const;  // ném nếu mã lạ
    bool            contains(const std::string& code) const noexcept;
    std::size_t     availableCount() const noexcept;
    std::vector<std::pair<std::string, TicketCardState>> states() const;  // (bổ sung) để lưu

private:
    std::vector<std::string>               order_;
    std::map<std::string, TicketCardState> states_;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_TICKET_CARD_POOL_H
