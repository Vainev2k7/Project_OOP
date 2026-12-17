#ifndef PARKING_DOMAIN_CASH_ENTRY_H
#define PARKING_DOMAIN_CASH_ENTRY_H

#include "DateTime.h"
#include "Money.h"
#include "Types.h"

#include <optional>
#include <stdexcept>

namespace parking {

enum class CashCategory {
    TicketFee,     // Tiền vé
    OvernightFee,   // Phí qua đêm
    LostTicketFine,   // Khoảng tiền phạt mất thẻ
    MonthlyPassRegister, //Đăng kí thẻ tháng
    MonthlyPassRenew, //Cấp lại thẻ tháng
    MonthlyPassLostFineAndReissue // Khoảng phạt khi mất thẻ và tiền cấp thẻ
};


class CashEntry {
public:
    CashEntry(long long entryId,
              const DateTime& time,
              CashCategory category,
              const Money& amount,
              bool collectedAtGate,
              std::optional<SessionId> sessionId = std::nullopt)
        : entryId_(entryId),
          time_(time),
          category_(category),
          amount_(amount),
          collectedAtGate_(collectedAtGate),
          sessionId_(sessionId) {
        if (entryId_ <= 0) {
            throw std::invalid_argument("CashEntry: entryId phai lon hon 0");
        }
        if (amount_.vnd() <= 0) {
            throw std::invalid_argument("CashEntry: so tien thu phai lon hon 0");
        }
        if (isMonthlyPassCategory(category_) && collectedAtGate_) {
            throw std::invalid_argument("CashEntry: khoan the thang phai co collectedAtGate == false");
        }
    }

    long long entryId() const { return entryId_; }
    const DateTime& time() const { return time_; }
    CashCategory category() const { return category_; }
    const Money& amount() const { return amount_; }
    bool collectedAtGate() const { return collectedAtGate_; }
    const std::optional<SessionId>& sessionId() const { return sessionId_; }

    static bool isMonthlyPassCategory(CashCategory cat) {
        return cat == CashCategory::MonthlyPassRegister ||
               cat == CashCategory::MonthlyPassRenew ||                         
               cat == CashCategory::MonthlyPassLostFineAndReissue;
    }

    bool operator==(const CashEntry& other) const {
        return entryId_ == other.entryId_ &&
               time_ == other.time_ &&
               category_ == other.category_ &&
               amount_ == other.amount_ &&
               collectedAtGate_ == other.collectedAtGate_ &&
               sessionId_ == other.sessionId_;
    }

    bool operator!=(const CashEntry& other) const {
        return !(*this == other);
    }

private:
    long long entryId_;
    DateTime time_;
    CashCategory category_;
    Money amount_;
    bool collectedAtGate_;
    std::optional<SessionId> sessionId_; // Người đọc code có thể không hiểu quy ước ngầm nếu gắn giá trị -1 hoặc 0 và không dùng con trỏ vì không cần cấp phát bộ nhớ Heap và không rò rỉ bộ nhớ.
};

} 

#endif 
