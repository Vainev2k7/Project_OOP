// src/domain/value/ExitQuote.cpp
#include "domain/value/ExitQuote.h"
#include "domain/common/DomainError.h"

namespace parking {

ExitQuote::ExitQuote(SessionId sessionId, ExitKind kind, const DateTime& quotedAt, const ExitCharges& charges)
    : sessionId_(sessionId), kind_(kind),
      reason_(kind == ExitKind::Normal ? ExitReason::Normal : ExitReason::LostTicketCard),
      quotedAt_(quotedAt), charges_(charges) {
    if (sessionId == 0) throw DomainError("ExitQuote: ma luot gui phai >= 1");
    if (charges.nights < 0) throw DomainError("ExitQuote: so dem khong duoc am");
    if (charges.nights == 0 && charges.overnightFee != Money(0))
        throw DomainError("ExitQuote: khong qua dem thi phi qua dem phai bang 0");
    if (kind == ExitKind::Normal && charges.penalty != Money(0))
        throw DomainError("ExitQuote: ra binh thuong khong co tien phat");
    (void)total();   // tổng tràn số thì báo giá không được tồn tại
}

// Mất thẻ (lượt/tháng) là ExitKind::LostCard; ra thường và nhầm biển số là Normal (không phạt).
ExitQuote::ExitQuote(SessionId sessionId, ExitReason reason, const DateTime& quotedAt, const ExitCharges& charges)
    : ExitQuote(sessionId, reason == ExitReason::LostTicketCard ? ExitKind::LostCard : ExitKind::Normal,
                quotedAt, charges) {
    reason_ = reason;
    // Thẻ tháng mất: phạt đã thu lúc báo mất nên lượt ra không phạt lần hai.
    if (reason == ExitReason::LostMonthlyPassInLot) kind_ = ExitKind::LostCard;
}

Money ExitQuote::total() const {
    return charges_.baseFee + charges_.overnightFee + charges_.penalty;
}

bool ExitQuote::sameChargesAs(const ExitQuote& o) const noexcept {
    return sessionId_ == o.sessionId_ && kind_ == o.kind_ && reason_ == o.reason_ &&
           charges_.baseFee == o.charges_.baseFee && charges_.nights == o.charges_.nights &&
           charges_.overnightFee == o.charges_.overnightFee && charges_.penalty == o.charges_.penalty;
}

bool ExitQuote::operator==(const ExitQuote& o) const noexcept {
    return sameChargesAs(o) && quotedAt_ == o.quotedAt_;
}

}  // namespace parking