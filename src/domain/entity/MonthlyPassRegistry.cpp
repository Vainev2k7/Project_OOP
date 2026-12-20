#include "domain/entity/MonthlyPassRegistry.h"

#include "domain/common/DomainError.h"

namespace parking {

std::string MonthlyPassRegistry::nextCode() const {
    std::string n = std::to_string(nextSeq_);
    while (n.size() < 4) n.insert(n.begin(), '0');
    return "MP-" + n;
}

const MonthlyPass* MonthlyPassRegistry::find(const std::string& code) const {
    auto it = passes_.find(code);
    return it == passes_.end() ? nullptr : it->second.get();
}

const MonthlyPass* MonthlyPassRegistry::findValidByPlate(const std::string& plate, DateTime now) const {
    for (const auto& kv : passes_) {
        const MonthlyPass& p = *kv.second;
        if (p.isActive() && p.plate() == plate && p.covers(now)) return &p;
    }
    return nullptr;
}

const MonthlyPass& MonthlyPassRegistry::registerPass(const std::string& plate, DateTime now) {
    if (findValidByPlate(plate, now) != nullptr)
        throw DomainError("Biển số " + plate + " đã có thẻ tháng còn hiệu lực");
    std::string code = nextCode();
    auto pass = std::make_unique<MonthlyPass>(code, plate, now);  // ném nếu biển số rỗng
    const MonthlyPass& ref = *pass;
    passes_.emplace(std::move(code), std::move(pass));
    ++nextSeq_;
    return ref;
}

const MonthlyPass& MonthlyPassRegistry::renewPass(const std::string& code, DateTime now) {
    auto it = passes_.find(code);
    if (it == passes_.end()) throw DomainError("Không tìm thấy thẻ tháng " + code);
    // Bất biến: mỗi biển số tối đa một thẻ còn hiệu lực. Gia hạn thẻ cũ không được tạo thêm thẻ thứ hai.
    for (const auto& kv : passes_) {
        const MonthlyPass& other = *kv.second;
        if (&other != it->second.get() && other.isActive() && other.plate() == it->second->plate() &&
            other.covers(now))
            throw DomainError("Biển số " + other.plate() + " đã có thẻ tháng khác còn hiệu lực: " + other.code());
    }
    it->second->renew(now);  // ném nếu đã khóa, không đổi gì
    return *it->second;
}

const MonthlyPass& MonthlyPassRegistry::reportLost(const std::string& code, DateTime now) {
    auto it = passes_.find(code);
    if (it == passes_.end()) throw DomainError("Không tìm thấy thẻ tháng " + code);
    MonthlyPass& old = *it->second;
    if (!old.isActive()) throw DomainError("Thẻ tháng " + code + " đã bị khóa");
    if (!old.covers(now)) throw DomainError("Thẻ tháng " + code + " đã hết hạn, không cấp lại");

    // Chuẩn bị đủ trước khi đổi: tạo thẻ mới (có thể ném) rồi mới chèn và khóa thẻ cũ.
    std::string newCode = nextCode();
    auto fresh = std::make_unique<MonthlyPass>(newCode, old.plate(), old.validFrom(), old.validTo());
    const MonthlyPass& ref = *fresh;
    passes_.emplace(std::move(newCode), std::move(fresh));
    ++nextSeq_;
    old.lock();
    return ref;
}

}  // namespace parking
