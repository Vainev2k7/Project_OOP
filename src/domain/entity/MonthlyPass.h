#ifndef PARKING_DOMAIN_MONTHLYPASS_H
#define PARKING_DOMAIN_MONTHLYPASS_H

#include <string>

#include "domain/common/LifetimeTrace.h"
#include "domain/value/DateTime.h"

namespace parking {

enum class PassStatus { Active, Locked };

// CAM KẾT (Entity, cấm copy): mã thẻ và biển số không rỗng; validTo luôn là 23:59:59 của một ngày
// và validTo >= validFrom; Locked là trạng thái cuối (không mở khóa, không gia hạn lại).
// Hiệu lực 30 ngày tính cả ngày cấp: cấp ngày 1 -> hết hạn 23:59:59 ngày 30 (00:00:00 ngày 31 đã hết).
// plate: biển số đã chuẩn hóa (giá trị của LicensePlate do Quý cung cấp); chỉ xe máy - việc kiểm tra
// loại xe do ParkingLot/registry nghiệp vụ đảm nhiệm vì MonthlyPass không biết VehicleType.
// Lưu ý phụ thuộc: tính ngày dựa trên epochOf()/fromEpoch() trong DateTimeEpoch.h (UTC), chạy được với cả DateTime của Phong lẫn của Quý.
class MonthlyPass {
public:
    static constexpr int kValidDays = 30;

    // Cấp mới: hiệu lực từ 00:00:00 ngày issuedAt đến 23:59:59 ngày thứ 30.
    MonthlyPass(std::string code, std::string plate, DateTime issuedAt);
    // Dựng lại (cấp lại mã mới giữ nguyên hạn / khôi phục từ tệp): validTo phải là 23:59:59.
    MonthlyPass(std::string code, std::string plate, DateTime validFrom, DateTime validTo);
    MonthlyPass(const MonthlyPass&) = delete;
    MonthlyPass& operator=(const MonthlyPass&) = delete;

    const std::string& code() const { return code_; }
    const std::string& plate() const { return plate_; }
    DateTime validFrom() const { return validFrom_; }
    DateTime validTo() const { return validTo_; }
    PassStatus status() const { return status_; }
    bool isActive() const { return status_ == PassStatus::Active; }

    // Chỉ xét thời gian (không xét khóa): validFrom <= t <= validTo.
    bool covers(DateTime t) const;

    // Còn hạn tại now -> nối tiếp thêm 30 ngày; đã hết hạn -> 30 ngày kể từ ngày now. Ném nếu Locked.
    void renew(DateTime now);
    void lock();  // ném nếu đã Locked

private:
    std::string code_;
    std::string plate_;
    DateTime validFrom_;
    DateTime validTo_;
    PassStatus status_;
    LifetimeTag tag_;  // khai báo cuối: ghi [CREATE] sau khi mọi trường đã hợp lệ
};

}  // namespace parking

#endif
