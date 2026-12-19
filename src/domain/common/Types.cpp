#include "domain/common/Types.h"

#include <cstddef>
#include <utility>
#include "domain/common/DomainError.h"

namespace parking {

namespace {

// Bảng tên <-> enum dùng chung cho toString/parse; mỗi enum một bảng.
template <typename E>
using NameEntry = std::pair<E, const char*>;

template <typename E, std::size_t N>
std::string nameOf(const NameEntry<E> (&table)[N], E value) {
    for (const auto& entry : table) {
        if (entry.first == value) return entry.second;
    }
    throw DomainError("Giá trị enum không hợp lệ");
}

template <typename E, std::size_t N>
E valueOf(const NameEntry<E> (&table)[N], const std::string& name, const char* what) {
    for (const auto& entry : table) {
        if (name == entry.second) return entry.first;
    }
    throw DomainError(std::string("Tên ") + what + " không hợp lệ: " + name);
}

const NameEntry<VehicleType> (&vehicleNames())[3] {
    static const NameEntry<VehicleType> table[] = {{VehicleType::Bicycle, "Bicycle"}, {VehicleType::Motorbike, "Motorbike"},
            {VehicleType::Car, "Car"}};
    return table;
}
const NameEntry<ZoneType> (&zoneNames())[3] {
    static const NameEntry<ZoneType> table[] = {{ZoneType::Bicycle, "Bicycle"}, {ZoneType::Motorbike, "Motorbike"},
            {ZoneType::Car, "Car"}};
    return table;
}
const NameEntry<CardKind> (&cardKindNames())[2] {
    static const NameEntry<CardKind> table[] = {{CardKind::Ticket, "Ticket"}, {CardKind::MonthlyPass, "MonthlyPass"}};
    return table;
}
const NameEntry<SessionStatus> (&sessionStatusNames())[2] {
    static const NameEntry<SessionStatus> table[] = {{SessionStatus::Open, "Open"}, {SessionStatus::Closed, "Closed"}};
    return table;
}
const NameEntry<TicketCardState> (&cardStateNames())[3] {
    static const NameEntry<TicketCardState> table[] = {{TicketCardState::Available, "Available"}, {TicketCardState::InUse, "InUse"},
            {TicketCardState::Invalidated, "Invalidated"}};
    return table;
}
const NameEntry<PassStatus> (&passStatusNames())[2] {
    static const NameEntry<PassStatus> table[] = {{PassStatus::Active, "Active"}, {PassStatus::Locked, "Locked"}};
    return table;
}
const NameEntry<HoldStatus> (&holdStatusNames())[2] {
    static const NameEntry<HoldStatus> table[] = {{HoldStatus::Active, "Active"}, {HoldStatus::Lifted, "Lifted"}};
    return table;
}
const NameEntry<OccupancyLevel> (&levelNames())[3] {
    static const NameEntry<OccupancyLevel> table[] = {{OccupancyLevel::Normal, "Normal"}, {OccupancyLevel::NearFull, "NearFull"},
            {OccupancyLevel::Full, "Full"}};
    return table;
}
const NameEntry<ExitReason> (&exitReasonNames())[4] {
    static const NameEntry<ExitReason> table[] = {{ExitReason::Normal, "Normal"}, {ExitReason::LostTicketCard, "LostTicketCard"},
            {ExitReason::PlateMismatch, "PlateMismatch"},
            {ExitReason::LostMonthlyPassAlreadyCharged, "LostMonthlyPassAlreadyCharged"}};
    return table;
}
const NameEntry<CashCategory> (&cashNames())[7] {
    static const NameEntry<CashCategory> table[] = {{CashCategory::TicketBase, "TicketBase"},
            {CashCategory::ExpiredPassBase, "ExpiredPassBase"},
            {CashCategory::OvernightFee, "OvernightFee"},
            {CashCategory::LostTicketPenalty, "LostTicketPenalty"},
            {CashCategory::PassRegister, "PassRegister"},
            {CashCategory::PassRenew, "PassRenew"},
            {CashCategory::PassLostPenaltyAndReissue, "PassLostPenaltyAndReissue"}};
    return table;
}

}  // namespace

std::size_t zoneIndex(ZoneType zone) noexcept {
    switch (zone) {
        case ZoneType::Bicycle:   return 0;
        case ZoneType::Motorbike: return 1;
        case ZoneType::Car:       return 2;
    }
    return 0;
}

ZoneType defaultZoneFor(VehicleType vehicle) noexcept {
    switch (vehicle) {
        case VehicleType::Bicycle:   return ZoneType::Bicycle;
        case VehicleType::Motorbike: return ZoneType::Motorbike;
        case VehicleType::Car:       return ZoneType::Car;
    }
    return ZoneType::Bicycle;
}

bool isGateCategory(CashCategory category) noexcept {
    switch (category) {
        case CashCategory::TicketBase:
        case CashCategory::ExpiredPassBase:
        case CashCategory::OvernightFee:
        case CashCategory::LostTicketPenalty:
            return true;
        default:
            return false;
    }
}

std::string toString(VehicleType v)     { return nameOf(vehicleNames(), v); }
std::string toString(ZoneType z)        { return nameOf(zoneNames(), z); }
std::string toString(CardKind k)        { return nameOf(cardKindNames(), k); }
std::string toString(SessionStatus s)   { return nameOf(sessionStatusNames(), s); }
std::string toString(TicketCardState s) { return nameOf(cardStateNames(), s); }
std::string toString(PassStatus s)      { return nameOf(passStatusNames(), s); }
std::string toString(HoldStatus s)      { return nameOf(holdStatusNames(), s); }
std::string toString(OccupancyLevel l)  { return nameOf(levelNames(), l); }
std::string toString(ExitReason r)      { return nameOf(exitReasonNames(), r); }
std::string toString(CashCategory c)    { return nameOf(cashNames(), c); }

VehicleType parseVehicleType(const std::string& s)         { return valueOf(vehicleNames(), s, "loại xe"); }
ZoneType parseZoneType(const std::string& s)               { return valueOf(zoneNames(), s, "phân khu"); }
CardKind parseCardKind(const std::string& s)               { return valueOf(cardKindNames(), s, "loại thẻ"); }
SessionStatus parseSessionStatus(const std::string& s)     { return valueOf(sessionStatusNames(), s, "trạng thái lượt"); }
TicketCardState parseTicketCardState(const std::string& s) { return valueOf(cardStateNames(), s, "trạng thái thẻ lượt"); }
PassStatus parsePassStatus(const std::string& s)           { return valueOf(passStatusNames(), s, "trạng thái thẻ tháng"); }
HoldStatus parseHoldStatus(const std::string& s)           { return valueOf(holdStatusNames(), s, "trạng thái tạm giữ"); }
OccupancyLevel parseOccupancyLevel(const std::string& s)   { return valueOf(levelNames(), s, "mức lấp đầy"); }
ExitReason parseExitReason(const std::string& s)           { return valueOf(exitReasonNames(), s, "lý do ra"); }
CashCategory parseCashCategory(const std::string& s)       { return valueOf(cashNames(), s, "khoản thu"); }

}  // namespace parking
