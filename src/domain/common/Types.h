#ifndef PARKING_DOMAIN_TYPES_H
#define PARKING_DOMAIN_TYPES_H
#include <cstdint>
#include <string>

namespace parking
{
    enum class VehicleType
    {
        Bicycle = 0,
        Motorbike = 1,
        Car = 2
    };
    // Khai bao truoc
    enum class HoldStation;
    enum class HoldStatus
    {
        Active,
        Lifted
    };
    enum class ExitKind
    {
        Normal,
        LostCard
    }; // ra bình thường / ra ngoại lệ (mất thẻ)
    // --- Bổ sung từ khung của Phong (nhánh TranNguyenPhong_), giữ nguyên tên/giá trị ---
    // Phân khu đỗ xe (cùng thứ tự với VehicleType).
    enum class ZoneType
    {
        Bicycle = 0,
        Motorbike = 1,
        Car = 2
    };
    // Lý do ra bãi.
    enum class ExitReason
    {
        Normal = 0,
        LostTicketCard = 1,
        LostMonthlyPassInLot = 2,
        PlateTypo = 3
    };

    // --- Phần Huy (ParkingSession) ---
    enum class CardKind
    {
        Ticket = 0,
        MonthlyPass = 1
    };
    enum class SessionStatus
    {
        Open,
        Closed
    };

    // SessionId : ma luot gui xe, dung de dinh danh mot luot gui xe.
    using SessionId = std::uint64_t;
    // HoldId : ma giu cho, dung de dinh danh mot lenh tam giu o YC2
    using HoldId = std::uint64_t;
    // Khai bao trimCopy()
    std::string trimCopy(const std::string &input);
} // namespace parking

#endif // PARKING_DOMAIN_DOMAINERROR_H