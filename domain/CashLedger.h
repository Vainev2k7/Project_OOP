#ifndef PARKING_DOMAIN_CASH_LEDGER_H
#define PARKING_DOMAIN_CASH_LEDGER_H

#include "CashEntry.h"

#include <stdexcept>
#include <utility>
#include <vector>

namespace parking {

class CashLedger {
public:
    void record(CashEntry entry) {
        if (!entries_.empty() && entry.entryId() <= entries_.back().entryId()) {
            throw std::invalid_argument("CashLedger: entryId phai tang dan nghiem ngat");
        }
        entries_.push_back(std::move(entry));
    }

    // Truy van tat ca khoan thu trong nua khoang [from, to)
    std::vector<CashEntry> entriesIn(const DateTime& from, const DateTime& to) const {
        if (to < from) {
            throw std::invalid_argument("CashLedger::entriesIn: moc 'to' khong duoc nho hon 'from'");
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

    const std::vector<CashEntry>& allEntries() const {
        return entries_;
    }

    std::size_t size() const {
        return entries_.size();
    }

private:
    std::vector<CashEntry> entries_;
};

} 

#endif 
