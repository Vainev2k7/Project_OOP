#ifndef PARKING_DOMAIN_SHIFT_REPORT_DATA_H
#define PARKING_DOMAIN_SHIFT_REPORT_DATA_H

#include "DateTime.h"
#include "Money.h"
#include "Types.h"

#include <array>
#include <stdexcept>

namespace parking {

enum class ReportMode {
    Preview,    // Xem giua ca, khong doi moc ca
    CloseShift  // Chot ca, chuyen moc ca sang shiftEnd
};

class ShiftReportGenerator;

// Cam ket (D3 Muc 2.1):
// - carriedOver + entries - exits == remainingTotal == tong remainingByZone
// - gateRevenue <= totalRevenue
// - Chi ShiftReportGenerator duoc phep tao
class ShiftReportData {
public:
    const DateTime& shiftStart() const { return shiftStart_; }
    const DateTime& shiftEnd() const { return shiftEnd_; }
    ReportMode mode() const { return mode_; }

    // Phan 1: Luu luong & ton bai
    int carriedOver() const { return carriedOver_; }
    int entries() const { return entries_; }
    int exits() const { return exits_; }
    int remainingTotal() const { return remainingTotal_; }
    const std::array<int, 3>& remainingByZone() const { return remainingByZone_; }
    int remainingInZone(ZoneType zone) const {
        return remainingByZone_[static_cast<std::size_t>(zone)];
    }

    // Phan 2: Doanh thu
    const Money& gateRevenue() const { return gateRevenue_; }
    const Money& managementRevenue() const { return managementRevenue_; }
    const Money& totalRevenue() const { return totalRevenue_; }

    // Phan 3: Thong ke ngoai le ban giao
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
            throw std::invalid_argument("ShiftReportData: shiftEnd khong duoc nho hon shiftStart");
        }
        if (carriedOver_ < 0 || entries_ < 0 || exits_ < 0 || remainingTotal_ < 0) {
            throw std::invalid_argument("ShiftReportData: so luong xe khong duoc am");
        }
        int zoneSum = 0;
        for (int z : remainingByZone_) {
            if (z < 0) {
                throw std::invalid_argument("ShiftReportData: ton bai theo phan khu khong duoc am");
            }
            zoneSum += z;
        }
        if (carriedOver_ + entries_ - exits_ != remainingTotal_ || remainingTotal_ != zoneSum) {
            throw std::logic_error("ShiftReportData: vi pham bat bien can bang luu luong xe");
        }
        if (gateRevenue_.vnd() > totalRevenue_.vnd() ||
            (gateRevenue_ + managementRevenue_) != totalRevenue_) {
            throw std::logic_error("ShiftReportData: vi pham bat bien doanh thu (gateRevenue <= totalRevenue)");
        }
        if (normalExits_ + lostTicketCardExits_ + lostMonthlyPassExits_ + plateTypoExits_ != exits_) {
            throw std::logic_error("ShiftReportData: tong phan loai luot ra khong khop exits");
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

} 

#endif 
