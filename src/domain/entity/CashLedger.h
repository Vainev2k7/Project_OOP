#ifndef PARKING_DOMAIN_ENTITY_CASH_LEDGER_H
#define PARKING_DOMAIN_ENTITY_CASH_LEDGER_H

#include "domain/common/DomainError.h"
#include "domain/value/CashEntry.h"

#include <cstddef>
#include <utility>
#include <vector>

namespace parking {

// CAM KẾT:
// - Entity sổ quỹ duy nhất, không cho phép copy (= delete).
// - Các bản ghi CashEntry lưu theo thứ tự entryId tăng dần nghiêm ngặt.
// - Chỉ ghi thêm (append-only), không sửa hay xóa khoản thu đã chốt.
class CashLedger {
public:
    CashLedger() = default;
    CashLedger(const CashLedger&) = delete;
    CashLedger& operator=(const CashLedger&) = delete;
    CashLedger(CashLedger&&) = default;
    CashLedger& operator=(CashLedger&&) = default;

    void record(CashEntry entry) {
        if (!entries_.empty() && entry.entryId() <= entries_.back().entryId()) {
            throw DomainError("CashLedger: entryId phải tăng dần nghiêm ngặt");
        }
        entries_.push_back(std::move(entry));
    }

    // Truy vấn tất cả khoản thu trong nửa khoảng [from, to)
    std::vector<CashEntry> entriesIn(const DateTime& from, const DateTime& to) const {
        if (to < from) {
            throw DomainError("CashLedger::entriesIn: mốc 'to' không được nhỏ hơn 'from'");
        }
        std::vector<CashEntry> result;
        for (const auto& entry : entries_) {
            if (entry.time() >= from && entry.time() < to) {
                result.push_back(entry);
            }
        }
        return result;
    }

    long long nextEntryId() const {
        return entries_.empty() ? 1 : (entries_.back().entryId() + 1);
    }

    const std::vector<CashEntry>& allEntries() const { return entries_; }
    std::size_t size() const { return entries_.size(); }

private:
    std::vector<CashEntry> entries_;
};

} // namespace parking

#endif // PARKING_DOMAIN_ENTITY_CASH_LEDGER_H
