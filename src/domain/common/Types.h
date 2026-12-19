#ifndef PARKING_DOMAIN_TYPES_H
#define PARKING_DOMAIN_TYPES_H

#include <cstddef>
#include <cstdint>
#include <string>

namespace parking {

using SessionId   = std::uint64_t;   // >= 1; 0 = không có
using HoldId      = std::uint64_t;
using CashEntryId = std::uint64_t;

enum class VehicleType     { Bicycle, Motorbike, Car };
enum class ZoneType        { Bicycle, Motorbike, Car };
enum class CardKind        { Ticket, MonthlyPass };
enum class SessionStatus   { Open, Closed };
enum class TicketCardState { Available, InUse, Invalidated };
enum class PassStatus      { Active, Locked };
enum class HoldStatus      { Active, Lifted };
enum class OccupancyLevel  { Normal, NearFull, Full };
enum class ExitReason      { Normal, LostTicketCard, PlateMismatch,          // PlateMismatch: (bổ sung)
                             LostMonthlyPassAlreadyCharged };
enum class CashCategory    { TicketBase, ExpiredPassBase, OvernightFee, LostTicketPenalty,
                             PassRegister, PassRenew, PassLostPenaltyAndReissue };

std::size_t zoneIndex(ZoneType zone) noexcept;            // Bicycle=0, Motorbike=1, Car=2
ZoneType    defaultZoneFor(VehicleType vehicle) noexcept;  // cùng tên loại
bool        isGateCategory(CashCategory category) noexcept; // 4 khoản đầu thu tại cổng

// Chuyển đổi tên <-> enum, dùng khi lưu/nạp và khi in. parse… ném DomainError nếu tên lạ.
std::string toString(VehicleType v);     VehicleType     parseVehicleType(const std::string& s);
std::string toString(ZoneType z);        ZoneType        parseZoneType(const std::string& s);
std::string toString(CardKind k);        CardKind        parseCardKind(const std::string& s);
std::string toString(SessionStatus s);   SessionStatus   parseSessionStatus(const std::string& s);
std::string toString(TicketCardState s); TicketCardState parseTicketCardState(const std::string& s);
std::string toString(PassStatus s);      PassStatus      parsePassStatus(const std::string& s);
std::string toString(HoldStatus s);      HoldStatus      parseHoldStatus(const std::string& s);
std::string toString(OccupancyLevel l);  OccupancyLevel  parseOccupancyLevel(const std::string& s);
std::string toString(ExitReason r);      ExitReason      parseExitReason(const std::string& s);
std::string toString(CashCategory c);    CashCategory    parseCashCategory(const std::string& s);

}  // namespace parking

#endif  // PARKING_DOMAIN_TYPES_H
