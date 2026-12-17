#ifndef PARKING_DOMAIN_SHIFT_REPORT_GENERATOR_H
#define PARKING_DOMAIN_SHIFT_REPORT_GENERATOR_H

#include "CashLedger.h"
#include "IReportExporter.h"
#include "SessionRegistry.h"
#include "ShiftReportData.h"

#include <array>
#include <stdexcept>

namespace parking {

// Cam ket (D3 Muc 2.3 & Quyet dinh D1 Muc 7.4):
// - Doc truc tiep tu SessionRegistry va CashLedger qua const& (nguon su that duy nhat)
// - Cac ca [shiftStart, shiftEnd) noi tiep nhau, khong chong lan, khong bo sot
// - Xem giua ca (Preview) la thao tac chi doc, khong doi trang thai
// - Loi xuat bao cao khong lam doi so sach hay moc ca
class ShiftReportGenerator {
public:
    ShiftReportGenerator(const SessionRegistry& sessions,
                         const CashLedger& ledger,
                         const DateTime& initialShiftStart)
        : sessions_(sessions),
          ledger_(ledger),
          currentShiftStart_(initialShiftStart) {}

    // Tong hop so lieu bao cao tren nua khoang [currentShiftStart_, at)
    ShiftReportData build(ReportMode mode, const DateTime& at) const {
        if (at < currentShiftStart_) {
            throw std::invalid_argument(
                "ShiftReportGenerator::build: thoi diem bao cao nho hon moc dau ca");
        }

        const DateTime& start = currentShiftStart_;
        const DateTime& end = at;

        int carriedOver = 0;
        int entries = 0;
        int exits = 0;
        int remainingTotal = 0;
        std::array<int, 3> remainingByZone{0, 0, 0};

        int normalExits = 0;
        int lostTicketCardExits = 0;
        int lostMonthlyPassExits = 0;
        int plateTypoExits = 0;

        for (const auto& sessionPtr : sessions_.allSessions()) {
            const ParkingSession& s = *sessionPtr;
            const DateTime& inTime = s.entryTime();
            const bool isOpen = s.isOpen();

            // 1. Ton dau ca: vao truoc 'start' va tai moc 'start' van con trong bai
            const bool presentAtStart = isOpen || (s.exitTime() >= start);
            if (inTime < start && presentAtStart) {
                ++carriedOver;
            }

            // 2. Luot vao trong ca: entryTime thuoc [start, end)
            if (inTime >= start && inTime < end) {
                ++entries;
            }

            // 3. Luot ra trong ca: da dong va exitTime thuoc [start, end)
            if (!isOpen && s.exitTime() >= start && s.exitTime() < end) {
                ++exits;
                switch (s.exitReason()) {
                    case ExitReason::Normal:
                        ++normalExits;
                        break;
                    case ExitReason::LostTicketCard:
                        ++lostTicketCardExits;
                        break;
                    case ExitReason::LostMonthlyPassInLot:
                        ++lostMonthlyPassExits;
                        break;
                    case ExitReason::PlateTypo:
                        ++plateTypoExits;
                        break;
                }
            }

            // 4. Ton cuoi ca: vao truoc 'end' va tai moc 'end' van con trong bai
            const bool presentAtEnd = isOpen || (s.exitTime() >= end);
            if (inTime < end && presentAtEnd) {
                ++remainingTotal;
                ++remainingByZone[static_cast<std::size_t>(s.actualZone())];
            }
        }

        // 5. Tong hop doanh thu tu CashLedger trong [start, end)
        Money gateRevenue{0};
        Money managementRevenue{0};
        Money totalRevenue{0};

        for (const auto& entry : ledger_.entriesIn(start, end)) {
            totalRevenue = totalRevenue + entry.amount();
            if (entry.collectedAtGate()) {
                gateRevenue = gateRevenue + entry.amount();
            } else {
                managementRevenue = managementRevenue + entry.amount();
            }
        }

        // ShiftReportGenerator la friend cua ShiftReportData nen duoc phep goi constructor private
        return ShiftReportData(
            start,
            end,
            mode,
            carriedOver,
            entries,
            exits,
            remainingTotal,
            remainingByZone,
            gateRevenue,
            managementRevenue,
            totalRevenue,
            normalExits,
            lostTicketCardExits,
            lostMonthlyPassExits,
            plateTypoExits
        );
    }

    // Uy thac xuat bao cao qua interface IReportExporter (khong doi moc ca)
    void exportTo(const ShiftReportData& data, IReportExporter& exporter) const {
        exporter.exportReport(data);
    }

    // Chot ca: chuyen moc dau ca moi = moc ket thuc ca vua chot
    // Chi duoc ParkingLot goi sau khi xuat tep va appendEvent thanh cong
    void closeShift(const DateTime& at) {
        if (at < currentShiftStart_) {
            throw std::invalid_argument(
                "ShiftReportGenerator::closeShift: moc chot ca nho hon moc dau ca");
        }
        currentShiftStart_ = at;
    }

    const DateTime& currentShiftStart() const {
        return currentShiftStart_;
    }

private:
    const SessionRegistry& sessions_; // Chi doc, khong so huu
    const CashLedger& ledger_;        // Chi doc, khong so huu
    DateTime currentShiftStart_;      // Moc bat dau ca hien tai
};

} 

#endif 