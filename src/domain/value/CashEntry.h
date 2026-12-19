#ifndef PARKING_DOMAIN_VALUE_CASH_ENTRY_H
#define PARKING_DOMAIN_VALUE_CASH_ENTRY_H

#include "domain/common/DomainError.h"
#include "domain/common/Types.h"
#include "domain/value/DateTime.h"
#include "domain/value/Money.h"

#include <optional>

namespace parking {

enum class CashCategory {
    TicketFee,                    // Tiền vé lượt
    OvernightFee,                 // Phí qua đêm
    LostTicketFine,               // Phạt mất thẻ lượt
    MonthlyPassRegister,          // Đăng ký thẻ tháng
    MonthlyPassRenew,             // Gia hạn thẻ tháng
    MonthlyPassLostFineAndReissue // Phạt mất thẻ tháng & cấp lại
};

// CAM KẾT:
// - Value Object bất biến (Rule of Zero), có so sánh bằng theo toàn bộ giá trị.
// - entryId_ > 0; amount_ > 0đ (không tạo CashEntry cho khoản 0đ).
// - Khoản thu thuộc nhóm thẻ tháng bắt buộc có collectedAtGate_ == false.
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
            throw DomainError("CashEntry: entryId phải lớn hơn 0");
        }
        if (amount_.vnd() <= 0) {
            throw DomainError("CashEntry: số tiền thu phải lớn hơn 0");
        }
        if (isMonthlyPassCategory(category_) && collectedAtGate_) {
            throw DomainError("CashEntry: khoản thẻ tháng phải có collectedAtGate == false");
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
    std::optional<SessionId> sessionId_;
};

} // namespace parking

#endif // PARKING_DOMAIN_VALUE_CASH_ENTRY_H
