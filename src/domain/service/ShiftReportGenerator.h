#ifndef PARKING_DOMAIN_SERVICE_SHIFT_REPORT_GENERATOR_H
#define PARKING_DOMAIN_SERVICE_SHIFT_REPORT_GENERATOR_H

#include "domain/common/DomainError.h"
#include "domain/entity/CashLedger.h"
#include "domain/entity/ParkingSession.h"
#include "domain/entity/SessionRegistry.h"
#include "domain/port/IReportExporter.h"
#include "domain/value/ShiftReportData.h"

#include <array>
#include <cstddef>

namespace parking {

// CAM KẾT:
// - Đọc trực tiếp từ SessionRegistry và CashLedger qua const& (nguồn sự thật duy nhất, không sở hữu).
// - Các ca [shiftStart, shiftEnd) nối tiếp nhau, không chồng lấn, không bỏ sót.
// - Xem giữa ca (Preview) là thao tác chỉ đọc, không đổi trạng thái hay mốc ca.
// - Lỗi xuất báo cáo không làm đổi sổ sách hay mốc ca.
class ShiftReportGenerator {
public:
    ShiftReportGenerator(const SessionRegistry& sessions,
                         const CashLedger& ledger,
                         const DateTime& initialShiftStart)
        : sessions_(sessions),
          ledger_(ledger),
          currentShiftStart_(initialShiftStart) {}

    // Tổng hợp số liệu báo cáo trên nửa khoảng [currentShiftStart_, at)
    ShiftReportData build(ReportMode mode, const DateTime& at) const {
        if (at < currentShiftStart_) {
            throw DomainError(
                "ShiftReportGenerator::build: thời điểm báo cáo nhỏ hơn mốc đầu ca");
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

        for (const ParkingSession* sessionPtr : sessions_.allSessions()) {
            const ParkingSession& s = *sessionPtr;
            const DateTime& inTime = s.entryTime();
            const bool isOpen = s.isOpen();

            // 1. Tồn đầu ca: vào trước 'start' và tại mốc 'start' vẫn còn trong bãi
            const bool presentAtStart = isOpen || (*s.exitTime() >= start);
            if (inTime < start && presentAtStart) {
                ++carriedOver;
            }

            // 2. Lượt vào trong ca: entryTime thuộc [start, end)
            if (inTime >= start && inTime < end) {
                ++entries;
            }

            // 3. Lượt ra trong ca: đã đóng và exitTime thuộc [start, end)
            if (!isOpen && *s.exitTime() >= start && *s.exitTime() < end) {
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

            // 4. Tồn cuối ca: vào trước 'end' và tại mốc 'end' vẫn còn trong bãi
            const bool presentAtEnd = isOpen || (*s.exitTime() >= end);
            if (inTime < end && presentAtEnd) {
                ++remainingTotal;
                ++remainingByZone[static_cast<std::size_t>(s.zoneType())];
            }
        }

        // 5. Tổng hợp doanh thu từ CashLedger trong [start, end)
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
            plateTypoExits);
    }

    // Ủy thác xuất báo cáo qua interface IReportExporter (không đổi mốc ca)
    void exportTo(const ShiftReportData& data, IReportExporter& exporter) const {
        exporter.exportReport(data);
    }

    // Chốt ca: chuyển mốc đầu ca mới = mốc kết thúc ca vừa chốt
    // Chỉ được ParkingLot gọi sau khi xuất tệp và appendEvent thành công
    void closeShift(const DateTime& at) {
        if (at < currentShiftStart_) {
            throw DomainError(
                "ShiftReportGenerator::closeShift: mốc chốt ca nhỏ hơn mốc đầu ca");
        }
        currentShiftStart_ = at;
    }

    // Khôi phục mốc đầu ca khi nạp bản chụp từ lưu trữ (chỉ ParkingLot gọi khi loadFromStorage)
    void restoreShiftStart(const DateTime& start) {
        currentShiftStart_ = start;
    }

    const DateTime& currentShiftStart() const { return currentShiftStart_; }

private:
    const SessionRegistry& sessions_; // Chỉ đọc, không sở hữu
    const CashLedger& ledger_;        // Chỉ đọc, không sở hữu
    DateTime currentShiftStart_;      // Mốc bắt đầu ca hiện tại
};

} // namespace parking

#endif // PARKING_DOMAIN_SERVICE_SHIFT_REPORT_GENERATOR_H
