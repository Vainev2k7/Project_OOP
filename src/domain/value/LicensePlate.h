#ifndef PARKING_DOMAIN_LICENSEPLATE_H
#define PARKING_DOMAIN_LICENSEPLATE_H

#include <string>

namespace parking {

class LicensePlate {
    // CAM KẾT:
    // - normalized_ đã cắt khoảng trắng đầu/cuối và viết hoa; dài [5, 15]; chỉ gồm A-Z, 0-9, '-', '.'.
    // - Bất biến; == và != so trên dạng chuẩn hoá; < chỉ để làm khoá std::map, không có nghĩa nghiệp vụ.
public:
    explicit LicensePlate(const std::string& raw);

    //Ham getter
    const std::string& value() const noexcept { return normalized_; }

    bool operator==(const LicensePlate& o) const noexcept { return normalized_ == o.normalized_; }
    bool operator!=(const LicensePlate& o) const noexcept { return !(*this == o); }
    bool operator<(const LicensePlate& o) const noexcept { return normalized_ < o.normalized_; }

private:
    std::string normalized_;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_LICENSEPLATE_H