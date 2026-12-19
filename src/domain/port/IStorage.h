#ifndef PARKING_DOMAIN_I_STORAGE_H
#define PARKING_DOMAIN_I_STORAGE_H

#include <cstdint>
#include <string>
#include <vector>
#include "domain/common/Types.h"
#include "domain/value/DateTime.h"
#include "domain/value/FeeSchedule.h"       // lấy FeeScheduleSpec

namespace parking {

// ---- DTO thô (bổ sung). Ngày giờ là chuỗi "YYYY-MM-DD HH:MM:SS", rỗng = không có. ----
struct ZoneRecord       { ZoneType type{}; int capacity = 0; int nearFullThreshold = 0; };   // Pho
struct TicketCardRecord { std::string code; TicketCardState state{}; };                      // Pho
struct PassRecord       { std::string code, plate, validFrom, validTo; PassStatus status{}; };// Pho
struct SessionRecord {                                                                        // Huy
    SessionId id = 0; VehicleType vehicleType{}; std::string plate; CardKind cardKind{};
    std::string cardCode; ZoneType parkedZone{}; std::string entryTime; FeeScheduleSpec fee;
    std::string policyKey; SessionStatus status{}; std::string exitTime;
    ExitReason exitReason{}; std::int64_t totalPaid = 0;
};
struct HoldRecord {                                                                           // Quý
    HoldId id = 0; SessionId sessionId = 0; std::string reason, createdBy, createdAt;
    HoldStatus status{}; std::string liftedBy, liftNote, liftedAt;
};
struct CashRecord {                                                                           // Phong
    CashEntryId id = 0; std::string at; CashCategory category{}; bool atGate = false;
    std::int64_t amount = 0; SessionId sessionId = 0;
};
struct LotSnapshotData {                                                                      // Phong
    int formatVersion = 1;
    FeeScheduleSpec currentFee;
    std::vector<ZoneRecord> zones;
    bool overflowMotorbikeToCar = false;
    std::vector<TicketCardRecord> ticketCards;
    std::vector<SessionRecord> sessions;
    std::vector<PassRecord> passes;
    std::vector<HoldRecord> holds;
    std::vector<CashRecord> cash;
    std::string lastShiftEnd;
    int nextPassNumber = 1;
};
struct StorageEvent { std::string at; std::string type; std::string detail; };

// Hợp đồng: chỉ đọc/ghi thô, không kiểm tra quy tắc nghiệp vụ, không bỏ bản ghi;
// lỗi I/O -> ném (IoError ở infrastructure); ghi thất bại không để tệp đích dở dang.
class IStorage {
public:
    virtual ~IStorage() = default;
    virtual bool            hasSnapshot() const = 0;
    virtual LotSnapshotData loadSnapshot() const = 0;
    virtual void            saveSnapshot(const LotSnapshotData& data) = 0;
    virtual void            appendEvent(const StorageEvent& event) = 0;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_I_STORAGE_H
