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

void MonthlyPassRegistry::checkRegistrable(const std::string& plate, DateTime now) const {
    if (plate.empty()) throw DomainError("Biển số của thẻ tháng không được rỗng");
    if (findValidByPlate(plate, now) != nullptr)
        throw DomainError("Biển số " + plate + " đã có thẻ tháng còn hiệu lực");
}

void MonthlyPassRegistry::checkRenewable(const std::string& code, DateTime now) const {
    const MonthlyPass* p = find(code);
    if (p == nullptr) throw DomainError("Không tìm thấy thẻ tháng " + code);
    if (!p->isActive()) throw DomainError("Thẻ tháng " + code + " đã bị khóa, không thể gia hạn");
    // Bất biến: mỗi biển số tối đa một thẻ còn hiệu lực. Gia hạn thẻ cũ không được tạo thêm thẻ thứ hai.
    for (const auto& kv : passes_) {
        const MonthlyPass& other = *kv.second;
        if (&other != p && other.isActive() && other.plate() == p->plate() && other.covers(now))
            throw DomainError("Biển số " + other.plate() + " đã có thẻ tháng khác còn hiệu lực: " + other.code());
    }
}

void MonthlyPassRegistry::checkLostReportable(const std::string& code, DateTime now) const {
    const MonthlyPass* p = find(code);
    if (p == nullptr) throw DomainError("Không tìm thấy thẻ tháng " + code);
    if (!p->isActive()) throw DomainError("Thẻ tháng " + code + " đã bị khóa");
    if (!p->covers(now)) throw DomainError("Thẻ tháng " + code + " đã hết hạn, không cấp lại");
}

const MonthlyPass& MonthlyPassRegistry::registerPass(const std::string& plate, DateTime now) {
    checkRegistrable(plate, now);
    std::string code = nextCode();
    auto pass = std::make_unique<MonthlyPass>(code, plate, now);
    const MonthlyPass& ref = *pass;
    passes_.emplace(std::move(code), std::move(pass));
    ++nextSeq_;
    return ref;
}

const MonthlyPass& MonthlyPassRegistry::renewPass(const std::string& code, DateTime now) {
    checkRenewable(code, now);
    MonthlyPass& p = *passes_.find(code)->second;
    p.renew(now);
    return p;
}

const MonthlyPass& MonthlyPassRegistry::reportLost(const std::string& code, DateTime now) {
    checkLostReportable(code, now);
    MonthlyPass& old = *passes_.find(code)->second;

    // Chuẩn bị đủ trước khi đổi: tạo thẻ mới (có thể ném) rồi mới chèn và khóa thẻ cũ.
    std::string newCode = nextCode();
    auto fresh = std::make_unique<MonthlyPass>(newCode, old.plate(), old.validFrom(), old.validTo());
    const MonthlyPass& ref = *fresh;
    passes_.emplace(std::move(newCode), std::move(fresh));
    ++nextSeq_;
    old.lock();
    return ref;
}

std::vector<const MonthlyPass*> MonthlyPassRegistry::all() const {
    std::vector<const MonthlyPass*> out;
    out.reserve(passes_.size());
    for (const auto& kv : passes_) out.push_back(kv.second.get());
    return out;
}

void MonthlyPassRegistry::restorePass(const std::string& code, const std::string& plate, DateTime validFrom,
                                      DateTime validTo, bool active) {
    if (passes_.count(code) != 0) throw DomainError("Mã thẻ tháng bị trùng khi khôi phục: " + code);
    auto pass = std::make_unique<MonthlyPass>(code, plate, validFrom, validTo);  // ném nếu dữ liệu sai
    if (!active) pass->lock();
    // Mã đã từng cấp không bao giờ cấp lại: đẩy bộ đếm qua mã lớn nhất đã thấy ("MP-NNNN").
    if (code.rfind("MP-", 0) == 0) {
        try {
            const int seq = std::stoi(code.substr(3));
            if (seq >= nextSeq_) nextSeq_ = seq + 1;
        } catch (...) {
            // mã không theo mẫu: không ảnh hưởng bộ đếm
        }
    }
    passes_.emplace(code, std::move(pass));
}

}  // namespace parking
