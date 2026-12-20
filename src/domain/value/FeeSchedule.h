#ifndef PARKING_DOMAIN_FEESCHEDULE_H
#define PARKING_DOMAIN_FEESCHEDULE_H

#include "domain/common/Types.h"
#include "domain/value/DateTime.h"
#include "domain/value/Money.h"

#include <array>

namespace parking {

// Dữ liệu đầu vào để tạo FeeSchedule. Không có cam kết riêng: FeeSchedule kiểm tra khi nhận.
// Giá trị mặc định = biểu phí của trường (README Mục 3.2).
struct FeeScheduleSpec {
    int version = 1;
    Money bicycleFee{1000};            // Thẻ lượt xe đạp 1.000đ
    Money motorbikeFee{4000};          // Thẻ lượt xe máy 4.000đ
    Money carFee{20000};               // Thẻ lượt ô tô 20.000đ
    Money monthlyFee{50000};           // Thẻ tháng (chỉ xe máy) 50.000đ / 30 ngày
    Money overnightFee{50000};         // Qua đêm 50.000đ / đêm
    Money lostCardPenalty{50000};      // Phạt mất thẻ 50.000đ
    Money reissueFee{20000};           // Cấp lại thẻ tháng 20.000đ
    TimeOfDay gateCloseTime{22, 0, 0}; // Đóng cổng 22:00:00
};

class FeeSchedule {
    // CAM KẾT:
    // - version_ >= 1; kiểm tra ở constructor.
    // - Có đủ giá thẻ lượt cho 3 loại xe; mọi khoản phí >= 0 (do kiểu Money bảo đảm).
    // - Giờ đóng cổng trong [00:00:00, 23:59:59] (do kiểu TimeOfDay bảo đảm).
    // - Bất biến: không setter; đổi giá = tạo FeeSchedule mới. Lượt gửi giữ bản sao.
public:
    explicit FeeSchedule(const FeeScheduleSpec& spec);
    //Cac ham getter chi goi cac ham sao chep constructor mac dinh khong nem loi
    int version() const noexcept { return version_; }
    Money ticketFeeFor(VehicleType type) const noexcept { return ticketFees_[static_cast<std::size_t>(type)]; }
    Money monthlyFee() const noexcept { return monthlyFee_; }
    Money overnightFee() const noexcept { return overnightFee_; }
    Money lostCardPenalty() const noexcept { return lostCardPenalty_; }
    Money reissueFee() const noexcept { return reissueFee_; }
    TimeOfDay gateCloseTime() const noexcept { return gateCloseTime_; }

    // Nhận xe khi giờ trong ngày <= giờ đóng cổng (22:00:00 được nhận, 22:00:01 bị chặn).
    bool isEntryAllowed(const DateTime& at) const { return at.timeOfDay() <= gateCloseTime_; }
    // Số mốc đóng cổng M thoả entry <= M < exit. Ném DomainError nếu exit < entry.
    int countOvernights(const DateTime& entryTime, const DateTime& exitTime) const;

    bool operator==(const FeeSchedule& other) const noexcept;
    bool operator!=(const FeeSchedule& other) const noexcept { return !(*this == other); }

private:
    int version_;
    std::array<Money, 3> ticketFees_;   // chỉ số = static_cast<size_t>(VehicleType)
    Money monthlyFee_;
    Money overnightFee_;
    Money lostCardPenalty_;
    Money reissueFee_;
    TimeOfDay gateCloseTime_;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_FEESCHEDULE_H