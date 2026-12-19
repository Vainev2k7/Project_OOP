#include "domain/value/FeeSchedule.h"
#include "domain/common/DomainError.h"

namespace parking {
namespace {

constexpr std::int64_t kSecondsPerDay = 86400;

}  // namespace

FeeSchedule::FeeSchedule(const FeeScheduleSpec& spec)
    : version_(spec.version),
      ticketFees_{{spec.bicycleFee, spec.motorbikeFee, spec.carFee}},   // hai lớp {} cho std::array
      monthlyFee_(spec.monthlyFee),
      overnightFee_(spec.overnightFee),
      lostCardPenalty_(spec.lostCardPenalty),
      reissueFee_(spec.reissueFee),
      gateCloseTime_(spec.gateCloseTime) {
    if (version_ < 1) throw DomainError("FeeSchedule: phiên bản phải >= 1");
}

int FeeSchedule::countOvernights(const DateTime& entryTime, const DateTime& exitTime) const {
    if (exitTime < entryTime) throw DomainError("FeeSchedule: giờ ra trước giờ vào");
    const std::int64_t entry = entryTime.secondsSinceEpoch();
    const std::int64_t exit = exitTime.secondsSinceEpoch();
    const int close = gateCloseTime_.secondOfDay();
    int nights = 0;
    for (std::int64_t day = entryTime.daysSinceEpoch(); day <= exitTime.daysSinceEpoch(); ++day) {
        const std::int64_t mark = day * kSecondsPerDay + close;   // mỗi ngày đúng một mốc đóng cổng
        if (entry <= mark && mark < exit) ++nights;
    }
    return nights;
}

bool FeeSchedule::operator==(const FeeSchedule& o) const noexcept {
    return version_ == o.version_ && ticketFees_ == o.ticketFees_ && monthlyFee_ == o.monthlyFee_ &&
           overnightFee_ == o.overnightFee_ && lostCardPenalty_ == o.lostCardPenalty_ &&
           reissueFee_ == o.reissueFee_ && gateCloseTime_ == o.gateCloseTime_;
}

}  // namespace parking