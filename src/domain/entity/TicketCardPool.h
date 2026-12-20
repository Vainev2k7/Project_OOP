#ifndef PARKING_DOMAIN_TICKETCARDPOOL_H
#define PARKING_DOMAIN_TICKETCARDPOOL_H

#include <cstddef>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace parking {

enum class CardState { Available, InUse, Invalidated };

// CAM KẾT (Entity, cấm copy): tập mã thẻ lượt không rỗng, không trùng, cố định từ constructor.
// Mỗi mã thuộc đúng MỘT trạng thái Available / InUse / Invalidated.
// Invalidated (thẻ mất) không bao giờ quay lại Available hoặc InUse.
// Thao tác sai ném DomainError và không đổi trạng thái.
class TicketCardPool {
public:
    explicit TicketCardPool(const std::vector<std::string>& codes);
    TicketCardPool(const TicketCardPool&) = delete;
    TicketCardPool& operator=(const TicketCardPool&) = delete;

    std::string acquire();                          // cấp thẻ Available đầu tiên; ném nếu hết thẻ
    void acquireSpecific(const std::string& code);  // cấp đúng mã (khôi phục/quét thẻ); ném nếu không Available
    void release(const std::string& code);          // InUse -> Available; ném nếu không phải InUse
    void invalidate(const std::string& code);       // InUse/Available -> Invalidated (mất thẻ)

    // Khôi phục trạng thái từng mã từ bản chụp: phải đúng tập mã của kho (không thừa, không thiếu, không trùng).
    // Kiểm tra hết rồi mới gán; ném thì không đổi gì.
    void restoreStates(const std::vector<std::pair<std::string, CardState>>& states);

    // Trạng thái từng mã theo thứ tự cấp (dùng để lưu bản chụp).
    std::vector<std::pair<std::string, CardState>> states() const;

    bool contains(const std::string& code) const;
    CardState stateOf(const std::string& code) const;  // ném nếu mã không thuộc kho
    std::size_t totalCount() const { return order_.size(); }
    std::size_t availableCount() const { return count(CardState::Available); }
    std::size_t inUseCount() const { return count(CardState::InUse); }
    std::size_t invalidatedCount() const { return count(CardState::Invalidated); }

private:
    std::size_t count(CardState s) const;
    std::map<std::string, CardState>::iterator mustFind(const std::string& code);

    std::vector<std::string> order_;  // thứ tự cấp thẻ ổn định
    std::map<std::string, CardState> states_;
};

}  // namespace parking

#endif
