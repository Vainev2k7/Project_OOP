// src/domain/value/ExitQuote.cpp
#include "domain/value/ExitQuote.h"
#include "domain/common/DomainError.h"

namespace parking {

ExitQuote::ExitQuote(SessionId sessionId, ExitKind kind, const DateTime& quotedAt, const ExitCharges& charges)
    : sessionId_(sessionId), kind_(kind), quotedAt_(quotedAt), charges_(charges) {
    if (sessionId == 0) throw DomainError("ExitQuote: mã lượt gửi phải >= 1");
    if (charges.nights < 0) throw DomainError("ExitQuote: số đêm không được âm");
    if (charges.nights == 0 && charges.overnightFee != Money(0))
        throw DomainError("ExitQuote: không qua đêm thì phí qua đêm phải bằng 0");
    if (kind == ExitKind::Normal && charges.penalty != Money(0))
        throw DomainError("ExitQuote: ra bình thường không có tiền phạt");
    (void)total();   // tổng tràn số thì báo giá không được tồn tại
}

Money ExitQuote::total() const {
    return charges_.baseFee + charges_.overnightFee + charges_.penalty;
}

bool ExitQuote::sameChargesAs(const ExitQuote& o) const noexcept {
    return sessionId_ == o.sessionId_ && kind_ == o.kind_ &&
           charges_.baseFee == o.charges_.baseFee && charges_.nights == o.charges_.nights &&
           charges_.overnightFee == o.charges_.overnightFee && charges_.penalty == o.charges_.penalty;
}

bool ExitQuote::operator==(const ExitQuote& o) const noexcept {
    return sameChargesAs(o) && quotedAt_ == o.quotedAt_;
}

}  // namespace parking