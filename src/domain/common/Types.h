#ifndef PARKING_DOMAIN_COMMON_TYPES_H
#define PARKING_DOMAIN_COMMON_TYPES_H

namespace parking {

// TẠM THỜI (placeholder) để khung domain_core biên dịch độc lập không phụ thuộc tests/.
// Quý thay bằng Types.h đầy đủ khi merge nhánh cá nhân (giữ nguyên tên kiểu/enum).
using SessionId = long long;

enum class ZoneType {
    Bicycle = 0,
    Motorbike = 1,
    Car = 2
};

enum class ExitReason {
    Normal = 0,
    LostTicketCard = 1,
    LostMonthlyPassInLot = 2,
    PlateTypo = 3
};

}  // namespace parking

#endif  // PARKING_DOMAIN_COMMON_TYPES_H
