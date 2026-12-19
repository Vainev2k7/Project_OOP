#ifndef PARKING_DOMAIN_VALUE_SHIFT_REPORT_DATA_H
#define PARKING_DOMAIN_VALUE_SHIFT_REPORT_DATA_H

#include "domain/common/DomainError.h"
#include "domain/common/Types.h"
#include "domain/value/DateTime.h"
#include "domain/value/Money.h"

#include <array>
#include <cstddef>

namespace parking {

enum class ReportMode {
    Preview,   // Xem giữa ca, không đổi mốc ca
    CloseShift // Chốt ca, chuyển mốc ca sang shiftEnd
};

class ShiftReportGenerator;

// CAM KẾT:
// - Value Object bất biến (Rule of Zero), chỉ ShiftReportGenerator được phép khởi tạo.
// - shiftEnd_ >= shiftStart_; mọi số lượng xe và tồn bãi đều >= 0.
// - carriedOver_ + entries_ - exits_ == remainingTotal_ == tổng remainingByZone_.
// - gateRevenue_ <= totalRevenue_ và gateRevenue_ + managementRevenue_ == totalRevenue_.
// - Tổng các loại lượt ra (normal + ngoại lệ) == exits_.
class ShiftReportData {
public:
    const DateTime& shiftStart() const { return shiftStart_; }
    const DateTime& shiftEnd() const { return shiftEnd_; }
    ReportMode mode() const { return mode_; }

    // Phần 1: Lưu lượng & tồn bãi
    int carriedOver() const { return carriedOver_; }
    int entries() const { return entries_; }
    int exits() const { return exits_; }
    int remainingTotal() const { return remainingTotal_; }
    const std::array<int, 3>& remainingByZone() const { return remainingByZone_; }
    int remainingInZone(ZoneType zone) const {
        return remainingByZone_[static_cast<std::size_t>(zone)];
    }

    // Phần 2: Doanh thu
    const Money& gateRevenue() const { return gateRevenue_; }
    const Money& managementRevenue() const { return managementRevenue_; }
    const Money& totalRevenue() const { return totalRevenue_; }

    // Phần 3: Thống kê ngoại lệ bàn giao
    int normalExits() const { return normalExits_; }
    int lostTicketCardExits() const { return lostTicketCardExits_; }
    int lostMonthlyPassExits() const { return lostMonthlyPassExits_; }
    int plateTypoExits() const { return plateTypoExits_; }
    int totalExceptionExits() const {
        return lostTicketCardExits_ + lostMonthlyPassExits_ + plateTypoExits_;
    }

    bool operator==(const ShiftReportData& other) const {
        return shiftStart_ == other.shiftStart_ &&
               shiftEnd_ == other.shiftEnd_ &&
               mode_ == other.mode_ &&
               carriedOver_ == other.carriedOver_ &&
               entries_ == other.entries_ &&
               exits_ == other.exits_ &&
               remainingTotal_ == other.remainingTotal_ &&
               remainingByZone_ == other.remainingByZone_ &&
               gateRevenue_ == other.gateRevenue_ &&
               managementRevenue_ == other.managementRevenue_ &&
               totalRevenue_ == other.totalRevenue_ &&
               normalExits_ == other.normalExits_ &&
               lostTicketCardExits_ == other.lostTicketCardExits_ &&
               lostMonthlyPassExits_ == other.lostMonthlyPassExits_ &&
               plateTypoExits_ == other.plateTypoExits_;
    }

    bool operator!=(const ShiftReportData& other) const {
        return !(*this == other);
    }

private:
    friend class ShiftReportGenerator;

    ShiftReportData(const DateTime& shiftStart,
                    const DateTime& shiftEnd,
                    ReportMode mode,
                    int carriedOver,
                    int entries,
                    int exits,
                    int remainingTotal,
                    const std::array<int, 3>& remainingByZone,
                    const Money& gateRevenue,
                    const Money& managementRevenue,
                    const Money& totalRevenue,
                    int normalExits,
                    int lostTicketCardExits,
                    int lostMonthlyPassExits,
                    int plateTypoExits)
        : shiftStart_(shiftStart),
          shiftEnd_(shiftEnd),
          mode_(mode),
          carriedOver_(carriedOver),
          entries_(entries),
          exits_(exits),
          remainingTotal_(remainingTotal),
          remainingByZone_(remainingByZone),
          gateRevenue_(gateRevenue),
          managementRevenue_(managementRevenue),
          totalRevenue_(totalRevenue),
          normalExits_(normalExits),
          lostTicketCardExits_(lostTicketCardExits),
          lostMonthlyPassExits_(lostMonthlyPassExits),
          plateTypoExits_(plateTypoExits) {
        if (shiftEnd_ < shiftStart_) {
            throw DomainError("ShiftReportData: shiftEnd không được nhỏ hơn shiftStart");
        }
        if (carriedOver_ < 0 || entries_ < 0 || exits_ < 0 || remainingTotal_ < 0) {
            throw DomainError("ShiftReportData: số lượng xe không được âm");
        }
        int zoneSum = 0;
        for (int z : remainingByZone_) {
            if (z < 0) {
                throw DomainError("ShiftReportData: tồn bãi theo phân khu không được âm");
            }
            zoneSum += z;
        }
        if (carriedOver_ + entries_ - exits_ != remainingTotal_ || remainingTotal_ != zoneSum) {
            throw DomainError("ShiftReportData: vi phạm bất biến cân bằng lưu lượng xe");
        }
        if (gateRevenue_.vnd() > totalRevenue_.vnd() ||
            (gateRevenue_ + managementRevenue_) != totalRevenue_) {
            throw DomainError("ShiftReportData: vi phạm bất biến doanh thu");
        }
        if (normalExits_ + lostTicketCardExits_ + lostMonthlyPassExits_ + plateTypoExits_ != exits_) {
            throw DomainError("ShiftReportData: tổng phân loại lượt ra không khớp exits");
        }
    }

    DateTime shiftStart_;
    DateTime shiftEnd_;
    ReportMode mode_;

    int carriedOver_;
    int entries_;
    int exits_;
    int remainingTotal_;
    std::array<int, 3> remainingByZone_;

    Money gateRevenue_;
    Money managementRevenue_;
    Money totalRevenue_;

    int normalExits_;
    int lostTicketCardExits_;
    int lostMonthlyPassExits_;
    int plateTypoExits_;
};

} // namespace parking

#endif // PARKING_DOMAIN_VALUE_SHIFT_REPORT_DATA_H
