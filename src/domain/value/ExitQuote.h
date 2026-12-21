// src/domain/value/ExitQuote.h
#ifndef PARKING_DOMAIN_EXITQUOTE_H
#define PARKING_DOMAIN_EXITQUOTE_H

#include "domain/common/Types.h"
#include "domain/value/DateTime.h"
#include "domain/value/Money.h"

namespace parking {

// Các khoản tiền của một báo giá, do pricing policy (của Huy) tính ra.
struct ExitCharges {
    Money baseFee{0};          // phí lượt (thẻ tháng: 0đ)
    int nights = 0;            // số đêm qua mốc đóng cổng
    Money overnightFee{0};     // tổng phí qua đêm
    Money penalty{0};          // phạt mất thẻ (+ cấp lại nếu là thẻ tháng)
};

class ExitQuote {
    // CAM KẾT:
    // - sessionId_ >= 1; nights >= 0; nights == 0 thì overnightFee == 0.
    // - Ra bình thường (Normal) thì penalty == 0.
    // - total() == baseFee + overnightFee + penalty (tính ra, không lưu riêng nên không thể lệch).
    // - Bất biến, value object: == và != so mọi trường, kể cả quotedAt.
public:
    ExitQuote(SessionId sessionId, ExitKind kind, const DateTime& quotedAt, const ExitCharges& charges);
    ExitQuote(SessionId sessionId, ExitReason reason, const DateTime& quotedAt, const ExitCharges& charges);

    SessionId sessionId() const noexcept { return sessionId_; }
    ExitKind kind() const noexcept { return kind_; }
    ExitReason reason() const noexcept { return reason_; }
    const DateTime& quotedAt() const noexcept { return quotedAt_; }
    Money baseFee() const noexcept { return charges_.baseFee; }
    int nights() const noexcept { return charges_.nights; }
    Money overnightFee() const noexcept { return charges_.overnightFee; }
    Money penalty() const noexcept { return charges_.penalty; }
    Money total() const;

    // Cùng lượt, cùng loại ra, cùng các khoản tiền (bỏ qua quotedAt).
    // confirmExit dùng để so báo giá cũ với báo giá tính lại tại now.
    bool sameChargesAs(const ExitQuote& other) const noexcept;

    bool operator==(const ExitQuote& other) const noexcept;
    bool operator!=(const ExitQuote& other) const noexcept { return !(*this == other); }

private:
    SessionId sessionId_;
    ExitKind kind_;
    ExitReason reason_;
    DateTime quotedAt_;
    ExitCharges charges_;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_EXITQUOTE_H