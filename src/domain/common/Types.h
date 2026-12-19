#ifndef PARKING_DOMAIN_TYPES_H
#define PARKING_DOMAIN_TYPES_H

namespace parking {

using SessionId = long long;

enum class ZoneType {
    Bicycle = 0,
    Motorbike = 1,
    Car = 2
};

enum class ExitReason {
    Normal,
    LostTicketCard,
    LostMonthlyPassInLot,
    PlateTypo
};

} 

#endif 
