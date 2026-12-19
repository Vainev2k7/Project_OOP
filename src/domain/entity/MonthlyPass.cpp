#include "domain/entity/MonthlyPass.h"

#include <utility>
#include "domain/common/DomainError.h"

namespace parking {

namespace {

constexpr int kPassLengthDays = 30;

// Các hàm kiểm tra chạy trong danh sách khởi tạo để đối tượng nửa vời không bao giờ ghi log CREATE.
std::string checkedCode(std::string code) {
    if (code.empty()) throw DomainError("Mã thẻ tháng không được rỗng");
    return code;
}

DateTime checkedFrom(const DateTime& from) {
    if (from != from.date()) throw DomainError("Hiệu lực thẻ tháng phải bắt đầu lúc 00:00:00");
    return from;
}

DateTime checkedTo(const DateTime& from, const DateTime& to) {
    if (to != to.endOfDay()) throw DomainError("Hiệu lực thẻ tháng phải kết thúc lúc 23:59:59");
    if (to < from) throw DomainError("Hạn thẻ tháng không được trước ngày bắt đầu");
    return to;
}

}  // namespace

MonthlyPass::MonthlyPass(std::string code, LicensePlate plate, const DateTime& startDay)
    : code_(checkedCode(std::move(code))), plate_(std::move(plate)),
      validFrom_(startDay.date()),
      validTo_(startDay.date().addDays(kPassLengthDays - 1).endOfDay()),
      status_(PassStatus::Active), tag_("MonthlyPass", code_) {}

MonthlyPass::MonthlyPass(std::string code, LicensePlate plate, const DateTime& validFrom,
                         const DateTime& validTo)
    : code_(checkedCode(std::move(code))), plate_(std::move(plate)),
      validFrom_(checkedFrom(validFrom)), validTo_(checkedTo(validFrom, validTo)),
      status_(PassStatus::Active), tag_("MonthlyPass", code_) {}

const std::string&  MonthlyPass::code() const noexcept  { return code_; }
const LicensePlate& MonthlyPass::plate() const noexcept { return plate_; }
DateTime            MonthlyPass::validFrom() const      { return validFrom_; }
DateTime            MonthlyPass::validTo() const        { return validTo_; }
PassStatus          MonthlyPass::status() const noexcept { return status_; }
bool                MonthlyPass::isLocked() const noexcept { return status_ == PassStatus::Locked; }

bool MonthlyPass::covers(const DateTime& t) const noexcept {
    return !isLocked() && validFrom_ <= t && t <= validTo_;
}

bool MonthlyPass::admits(const LicensePlate& p, const DateTime& t) const noexcept {
    return covers(t) && plate_ == p;
}

void MonthlyPass::renew(const DateTime& today) {
    if (isLocked()) throw DomainError("Thẻ tháng đã bị khóa, không gia hạn được");
    if (today.date() <= validTo_.date()) {
        // Còn hạn: nối thêm 30 ngày từ ngày kế tiếp ngày hết hạn.
        validTo_ = validTo_.addDays(kPassLengthDays).endOfDay();
    } else {
        // Đã hết hạn: tính 30 ngày mới từ hôm nay.
        DateTime newFrom = today.date();
        DateTime newTo = newFrom.addDays(kPassLengthDays - 1).endOfDay();
        validFrom_ = newFrom;
        validTo_ = newTo;
    }
    tag_.note("RENEW ", code_ + " hết hạn " + validTo_.toString());
}

void MonthlyPass::lock() {
    if (isLocked()) throw DomainError("Thẻ tháng đã bị khóa");
    status_ = PassStatus::Locked;
    tag_.note("LOCK  ", code_);
}

}  // namespace parking
