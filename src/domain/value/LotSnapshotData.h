#ifndef PARKING_DOMAIN_VALUE_LOT_SNAPSHOT_DATA_H
#define PARKING_DOMAIN_VALUE_LOT_SNAPSHOT_DATA_H

#include "domain/common/DomainError.h"
#include "domain/common/Types.h"
#include "domain/entity/TicketCardPool.h"
#include "domain/value/CashEntry.h"
#include "domain/value/DateTime.h"
#include "domain/value/FeeSchedule.h"
#include "domain/value/Money.h"

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace parking {

// Bản ghi phục vụ lưu trữ/khôi phục khoản thu (phần Phong - MC2).
struct CashRecord {
    long long entryId = 0;
    DateTime time;
    CashCategory category = CashCategory::TicketFee;
    Money amount{0};
    bool collectedAtGate = true;
    std::optional<SessionId> sessionId;

    bool operator==(const CashRecord& other) const {
        return entryId == other.entryId &&
               time == other.time &&
               category == other.category &&
               amount == other.amount &&
               collectedAtGate == other.collectedAtGate &&
               sessionId == other.sessionId;
    }

    bool operator!=(const CashRecord& other) const { return !(*this == other); }
};

// Lượt gửi (phần Huy): đủ dữ liệu để dựng lại qua constructor, gồm bản sao biểu phí lúc vào.
struct SessionRecord {
    SessionId id = 0;
    VehicleType vehicleType = VehicleType::Motorbike;
    ZoneType zoneType = ZoneType::Motorbike;
    CardKind cardKind = CardKind::Ticket;
    std::string cardCode;
    std::string plate;  // rỗng = không có biển số (xe đạp)
    DateTime entryTime;
    FeeScheduleSpec fee;
    std::string policyKey;
    bool closed = false;
    // Chỉ có nghĩa khi closed == true
    ExitReason exitReason = ExitReason::Normal;
    DateTime exitTime;
    Money baseFee{0};
    int nights = 0;
    Money overnightFee{0};
    Money penalty{0};
};

// Phần khôi phục của Pho (YC4/MC2). Mọi giá trị đều được kiểm lại bằng constructor/hàm restore của entity khi nạp.
struct ZoneRecord {
    ZoneType type = ZoneType::Bicycle;
    int capacity = 0;
    int occupied = 0;
    int nearFullThreshold = 0;  // số chỗ trống còn lại tối đa để coi là "Sắp đầy"
};

struct TicketCardRecord {
    std::string cardId;
    CardState state = CardState::Available;  // Available / InUse / Invalidated (mất thẻ, không quay lại)
};

struct PassRecord {
    std::string passId;
    std::string plate;
    DateTime validFrom;
    DateTime validTo;
    bool active = true;  // false = đã khóa (báo mất)
};

// Lệnh tạm giữ (phần Quý), gồm cả lệnh đã gỡ (lịch sử).
struct HoldRecord {
    HoldId holdId = 0;
    SessionId sessionId = 0;
    std::string reason;
    std::string createdBy;
    DateTime placedAt;
    bool active = true;
    std::string liftedBy;
    std::string liftNote;
    DateTime liftedAt;
};

// CAM KẾT:
// - Value Object chứa toàn bộ dữ liệu ảnh chụp trạng thái bãi xe để lưu/nạp từ IStorage.
// - Không phụ thuộc thư viện I/O; mọi kiểm tra tính hợp lệ thực hiện ở tầng Domain.
struct LotSnapshotData {
    DateTime shiftStart;
    bool overflowMotorbikeToCar = false;
    FeeScheduleSpec currentFee;
    std::vector<CashRecord> cashRecords;
    std::vector<SessionRecord> sessionRecords;
    std::vector<ZoneRecord> zoneRecords;
    std::vector<TicketCardRecord> ticketCardRecords;
    std::vector<PassRecord> passRecords;
    std::vector<HoldRecord> holdRecords;
};

// CAM KẾT:
// - Mã hóa / giải mã LotSnapshotData sang văn bản UTF-8 phân tách '|' (thoát '|' -> '\|', '\' -> '\\').
// - Thuần chuỗi std::string, không dùng <sstream>/<fstream>/<cstdio>.
// - Mọi bản ghi sai định dạng đều ném DomainError, không tự ý bỏ qua bản ghi lỗi.
class SnapshotCodec {
public:
    static std::string escapeField(const std::string& raw);
    static std::string unescapeField(const std::string& escaped);
    static std::vector<std::string> splitLine(const std::string& line);

    static std::string serialize(const LotSnapshotData& data);
    static LotSnapshotData deserialize(const std::string& text);
};

}  // namespace parking

#endif  // PARKING_DOMAIN_VALUE_LOT_SNAPSHOT_DATA_H
