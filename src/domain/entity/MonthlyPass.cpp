#include "domain/entity/MonthlyPass.h"

#include <cstdint>

#include "domain/common/DomainError.h"
#include "domain/value/DateTimeEpoch.h"

namespace parking {

namespace {
constexpr std::int64_t kDay = 86400;

std::int64_t startOfDay(DateTime t) {
    std::int64_t s = epochOf(t);
    std::int64_t d = s / kDay;
    if (s % kDay < 0) --d;  // làm tròn xuống với giá trị âm
    return d * kDay;
}

bool lessEq(DateTime a, DateTime b) { return !(b < a); }

void requireFields(const std::string& code, const std::string& plate) {
    if (code.empty()) throw DomainError("Mã thẻ tháng không được rỗng");
    if (plate.empty()) throw DomainError("Biển số của thẻ tháng không được rỗng");
}
}  // namespace

MonthlyPass::MonthlyPass(std::string code, std::string plate, DateTime issuedAt)
    : code_(std::move(code)),
      plate_(std::move(plate)),
      validFrom_(fromEpoch(startOfDay(issuedAt))),
      validTo_(fromEpoch(startOfDay(issuedAt) + kValidDays * kDay - 1)),
      status_(PassStatus::Active),
      tag_("MonthlyPass", "code=" + code_) {
    requireFields(code_, plate_);
}

MonthlyPass::MonthlyPass(std::string code, std::string plate, DateTime validFrom, DateTime validTo)
    : code_(std::move(code)),
      plate_(std::move(plate)),
      validFrom_(validFrom),
      validTo_(validTo),
      status_(PassStatus::Active),
      tag_("MonthlyPass", "code=" + code_) {
    requireFields(code_, plate_);
    if (epochOf(validTo_) - startOfDay(validTo_) != kDay - 1)
        throw DomainError("Hạn thẻ tháng phải kết thúc lúc 23:59:59");
    if (validTo_ < validFrom_) throw DomainError("Hạn thẻ tháng không được trước ngày bắt đầu");
}

bool MonthlyPass::covers(DateTime t) const { return lessEq(validFrom_, t) && lessEq(t, validTo_); }

void MonthlyPass::renew(DateTime now) {
    if (status_ == PassStatus::Locked) throw DomainError("Thẻ tháng " + code_ + " đã bị khóa, không thể gia hạn");
    if (lessEq(now, validTo_)) {
        validTo_ = fromEpoch(epochOf(validTo_) + kValidDays * kDay);  // nối tiếp
    } else {
        validFrom_ = fromEpoch(startOfDay(now));
        validTo_ = fromEpoch(startOfDay(now) + kValidDays * kDay - 1);
    }
}

void MonthlyPass::lock() {
    if (status_ == PassStatus::Locked) throw DomainError("Thẻ tháng " + code_ + " đã bị khóa");
    status_ = PassStatus::Locked;
    LifetimeTrace::log("[LOCK  ] MonthlyPass code=" + code_ + " status=Locked");
}

}  // namespace parking
