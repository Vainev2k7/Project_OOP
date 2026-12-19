#include "domain/entity/MonthlyPassRegistry.h"

#include <cstddef>
#include <utility>
#include "domain/common/DomainError.h"

namespace parking {

namespace {

const std::string kCodePrefix = "MP-";

// Lấy số từ mã dạng "MP-0001"; trả 0 nếu mã không theo dạng này.
int numberOfCode(const std::string& code) {
    if (code.size() <= kCodePrefix.size() || code.compare(0, kCodePrefix.size(), kCodePrefix) != 0) {
        return 0;
    }
    long long value = 0;
    for (std::size_t i = kCodePrefix.size(); i < code.size(); ++i) {
        if (code[i] < '0' || code[i] > '9') return 0;
        value = value * 10 + (code[i] - '0');
        if (value > 1000000000LL) return 0;
    }
    return static_cast<int>(value);
}

}  // namespace

std::string MonthlyPassRegistry::makeCode(int number) const {
    std::string digits = std::to_string(number);
    if (digits.size() < 4) digits.insert(0, 4 - digits.size(), '0');
    return kCodePrefix + digits;
}

const MonthlyPass& MonthlyPassRegistry::registerPass(const LicensePlate& plate, const DateTime& today) {
    for (const auto& entry : passes_) {
        if (entry.second->plate() == plate && entry.second->covers(today)) {
            throw DomainError("Biển số đã có thẻ tháng còn hạn: " + entry.first);
        }
    }
    auto pass = std::make_unique<MonthlyPass>(makeCode(nextNumber_), plate, today);
    const MonthlyPass& ref = *pass;
    passes_.emplace(ref.code(), std::move(pass));
    ++nextNumber_;
    return ref;
}

const MonthlyPass& MonthlyPassRegistry::renew(const std::string& code, const DateTime& today) {
    const auto it = passes_.find(code);
    if (it == passes_.end()) throw DomainError("Không tìm thấy thẻ tháng: " + code);
    it->second->renew(today);   // tự ném nếu Locked, giữ nguyên trạng thái khi lỗi
    return *it->second;
}

const MonthlyPass& MonthlyPassRegistry::reportLost(const std::string& code, const DateTime& /*today*/) {
    const auto it = passes_.find(code);
    if (it == passes_.end()) throw DomainError("Không tìm thấy thẻ tháng: " + code);
    MonthlyPass& old = *it->second;
    if (old.isLocked()) throw DomainError("Thẻ tháng đã bị khóa: " + code);

    // Dựng thẻ mới trước; chỉ khóa thẻ cũ sau khi mọi bước có thể ném đã xong.
    auto fresh = std::make_unique<MonthlyPass>(makeCode(nextNumber_), old.plate(),
                                               old.validFrom(), old.validTo());
    const MonthlyPass& ref = *fresh;
    passes_.emplace(ref.code(), std::move(fresh));
    ++nextNumber_;
    old.lock();
    return ref;
}

const MonthlyPass* MonthlyPassRegistry::findValidForEntry(const LicensePlate& plate,
                                                          const DateTime& at) const {
    for (const auto& entry : passes_) {
        if (entry.second->admits(plate, at)) return entry.second.get();
    }
    return nullptr;
}

const MonthlyPass* MonthlyPassRegistry::findByCode(const std::string& code) const {
    const auto it = passes_.find(code);
    return it == passes_.end() ? nullptr : it->second.get();
}

std::vector<const MonthlyPass*> MonthlyPassRegistry::all() const {
    std::vector<const MonthlyPass*> result;
    result.reserve(passes_.size());
    for (const auto& entry : passes_) result.push_back(entry.second.get());
    return result;
}

void MonthlyPassRegistry::restore(std::unique_ptr<MonthlyPass> pass, bool locked) {
    if (!pass) throw DomainError("Thẻ tháng nạp lại không được rỗng");
    if (passes_.find(pass->code()) != passes_.end()) {
        throw DomainError("Mã thẻ tháng bị trùng khi nạp: " + pass->code());
    }
    if (locked && !pass->isLocked()) pass->lock();
    const std::string code = pass->code();
    const int number = numberOfCode(code);
    passes_.emplace(code, std::move(pass));
    // Mã đã có trong sổ không bao giờ được cấp lại.
    if (number >= nextNumber_) nextNumber_ = number + 1;
}

int MonthlyPassRegistry::nextNumber() const noexcept { return nextNumber_; }

void MonthlyPassRegistry::restoreNextNumber(int next) {
    if (next < nextNumber_) throw DomainError("Số thẻ tháng kế tiếp sẽ trùng mã đã cấp");
    nextNumber_ = next;
}

}  // namespace parking
