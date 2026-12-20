#include "domain/ParkingLot.h"

#include "domain/common/DomainError.h"
#include "domain/value/LicensePlate.h"

#include <exception>
#include <memory>
#include <string>
#include <utility>

namespace parking {

namespace {
// Cấu hình mặc định (README: sức chứa/ngưỡng do nhà trường đặt; đổi được bằng changeZoneCapacity/Threshold).
constexpr int kDefaultZoneCapacity = 50;
constexpr int kDefaultNearFullThreshold = 5;
constexpr int kTicketCardCount = 150;  // shortcut: số thẻ lượt cố định, nâng lên cấu hình khi nhà trường cần

std::vector<std::string> defaultTicketCodes() {
    std::vector<std::string> codes;
    codes.reserve(kTicketCardCount);
    for (int i = 1; i <= kTicketCardCount; ++i) {
        std::string n = std::to_string(i);
        while (n.size() < 3) n.insert(n.begin(), '0');
        codes.push_back("TC-" + n);
    }
    return codes;
}
}  // namespace

ParkingLot::ParkingLot(IClock& clock, IStorage& storage, INotifier& notifier)
    : clock_(clock),
      storage_(storage),
      notifier_(notifier),
      passes_(),
      zones_{{Zone(ZoneKind::Bicycle, kDefaultZoneCapacity, kDefaultNearFullThreshold),
              Zone(ZoneKind::Motorbike, kDefaultZoneCapacity, kDefaultNearFullThreshold),
              Zone(ZoneKind::Car, kDefaultZoneCapacity, kDefaultNearFullThreshold)}},
      cards_(defaultTicketCodes()),
      sessions_(),
      ledger_(),
      reports_(sessions_, ledger_, clock_.now()),
      monitor_(notifier_),
      fee_(FeeScheduleSpec{}),
      overflowMotorbikeToCar_(false),
      lastSnapshotSaveFailed_(false) {}

bool ParkingLot::persist() {
    try {
        const std::string encoded = SnapshotCodec::serialize(snapshot());
        storage_.saveSnapshot(encoded);
        lastSnapshotSaveFailed_ = false;
        return true;
    } catch (const std::exception&) {
        lastSnapshotSaveFailed_ = true;
        return false;
    }
}

void ParkingLot::recordGateCash(CashCategory category,
                                const Money& amount,
                                std::optional<SessionId> sessionId) {
    // Quy tắc README 3.2: Không tạo CashEntry cho khoản 0đ.
    if (amount.vnd() == 0) {
        return;
    }

    const DateTime at = clock_.now();
    // Khởi tạo và kiểm tra toàn bộ bất biến CashEntry TRƯỚC khi ghi sổ / ghi log (Strong Guarantee).
    CashEntry entry(ledger_.nextEntryId(), at, category, amount, true, sessionId);

    const std::string eventLine =
        at.toString() + "|CASH_GATE|" + std::to_string(entry.entryId()) + "|" +
        std::to_string(static_cast<int>(category)) + "|" + std::to_string(amount.vnd()) + "|" +
        (sessionId.has_value() ? std::to_string(*sessionId) : "");
    storage_.appendEvent(eventLine);

    ledger_.record(std::move(entry));
    persist();
}

void ParkingLot::recordPassCash(CashCategory category, const Money& amount) {
    if (amount.vnd() == 0) {
        return;
    }

    const DateTime at = clock_.now();
    CashEntry entry(ledger_.nextEntryId(), at, category, amount, false, std::nullopt);

    const std::string eventLine =
        at.toString() + "|CASH_PASS|" + std::to_string(entry.entryId()) + "|" +
        std::to_string(static_cast<int>(category)) + "|" + std::to_string(amount.vnd());
    storage_.appendEvent(eventLine);

    ledger_.record(std::move(entry));
    persist();
}

ShiftReportData ParkingLot::previewShiftReport() const {
    return reports_.build(ReportMode::Preview, clock_.now());
}

ShiftReportData ParkingLot::exportShiftReport(ReportMode mode, IReportExporter& exporter) {
    const DateTime at = clock_.now();
    ShiftReportData data = reports_.build(mode, at);

    // Xuất báo cáo trước; nếu exporter ném lỗi (IoError), mốc ca giữ nguyên (Strong Guarantee).
    reports_.exportTo(data, exporter);

    if (mode == ReportMode::CloseShift) {
        const std::string eventLine =
            at.toString() + "|CLOSE_SHIFT|" + data.shiftStart().toString() + "|" +
            data.shiftEnd().toString() + "|" + std::to_string(data.totalRevenue().vnd());
        storage_.appendEvent(eventLine);
        reports_.closeShift(at);
        persist();
    }

    return data;
}

LotSnapshotData ParkingLot::snapshot() const {
    LotSnapshotData data;
    data.shiftStart = reports_.currentShiftStart();
    data.overflowMotorbikeToCar = overflowMotorbikeToCar_;

    for (const Zone& z : zones_) {
        ZoneRecord rec;
        rec.type = z.kind();
        rec.capacity = z.capacity();
        rec.occupied = z.occupied();
        rec.nearFullThreshold = z.nearFullThreshold();
        data.zoneRecords.push_back(rec);
    }
    for (const auto& st : cards_.states()) {
        TicketCardRecord rec;
        rec.cardId = st.first;
        rec.state = st.second;
        data.ticketCardRecords.push_back(rec);
    }
    for (const MonthlyPass* p : passes_.all()) {
        PassRecord rec;
        rec.passId = p->code();
        rec.plate = p->plate();
        rec.validFrom = p->validFrom();
        rec.validTo = p->validTo();
        rec.active = p->isActive();
        data.passRecords.push_back(rec);
    }

    for (const auto& sPtr : sessions_.allSessions()) {
        const ParkingSession& s = *sPtr;
        SessionRecord rec;
        rec.id = s.id();
        rec.actualZone = s.actualZone();
        rec.entryTime = s.entryTime();
        if (!s.isOpen()) {
            rec.exitTime = s.exitTime();
            rec.exitReason = s.exitReason();
        }
        data.sessionRecords.push_back(rec);
    }

    for (const auto& entry : ledger_.allEntries()) {
        CashRecord rec;
        rec.entryId = entry.entryId();
        rec.time = entry.time();
        rec.category = entry.category();
        rec.amount = entry.amount();
        rec.collectedAtGate = entry.collectedAtGate();
        rec.sessionId = entry.sessionId();
        data.cashRecords.push_back(rec);
    }

    return data;
}

bool ParkingLot::loadFromStorage() {
    const std::optional<std::string> raw = storage_.loadSnapshot();
    if (!raw.has_value()) {
        return false;  // Chưa có tệp bản chụp (lần chạy đầu tiên)
    }

    const LotSnapshotData data = SnapshotCodec::deserialize(*raw);

    // Strong Guarantee: dựng & kiểm tra toàn bộ trạng thái mới trên đối tượng tạm trước khi thay thế.
    SessionRegistry restoredSessions;
    for (const auto& rec : data.sessionRecords) {
        auto s = std::make_unique<ParkingSession>(rec.id, rec.actualZone, rec.entryTime);
        if (rec.exitTime.has_value()) {
            if (!rec.exitReason.has_value()) {
                throw DomainError("ParkingLot::loadFromStorage: lượt đã đóng nhưng thiếu ExitReason");
            }
            s->close(*rec.exitTime, *rec.exitReason);
        }
        restoredSessions.addSession(std::move(s));
    }

    CashLedger restoredLedger;
    for (const auto& rec : data.cashRecords) {
        CashEntry entry(rec.entryId, rec.time, rec.category, rec.amount,
                        rec.collectedAtGate, rec.sessionId);
        restoredLedger.record(std::move(entry));
    }

    // Phần của Pho: dựng/kiểm tra thẻ tháng, phân khu, kho thẻ lượt TRƯỚC khi đổi bất cứ thứ gì.
    MonthlyPassRegistry restoredPasses;
    for (const auto& rec : data.passRecords) {
        restoredPasses.restorePass(rec.passId, rec.plate, rec.validFrom, rec.validTo, rec.active);
    }

    std::array<bool, kZoneCount> seenZone{false, false, false};
    for (const auto& rec : data.zoneRecords) {
        const std::size_t idx = static_cast<std::size_t>(rec.type);
        if (idx >= kZoneCount || seenZone[idx]) throw DomainError("ParkingLot::loadFromStorage: phân khu trùng/không hợp lệ");
        seenZone[idx] = true;
        Zone check(rec.type, rec.capacity, rec.nearFullThreshold, rec.occupied);  // ném nếu vi phạm cam kết
        (void)check;
    }

    std::vector<std::pair<std::string, CardState>> cardStates;
    for (const auto& rec : data.ticketCardRecords) {
        if (!cards_.contains(rec.cardId)) throw DomainError("ParkingLot::loadFromStorage: mã thẻ lượt lạ: " + rec.cardId);
        cardStates.emplace_back(rec.cardId, rec.state);
    }
    if (!cardStates.empty() && cardStates.size() != cards_.totalCount()) {
        throw DomainError("ParkingLot::loadFromStorage: bản chụp kho thẻ lượt không đủ mã");
    }

    // Mọi dữ liệu đều hợp lệ -> thay thế nguyên khối (không làm hỏng tham chiếu const& trong reports_).
    for (const auto& rec : data.zoneRecords) {
        mutableZone(rec.type).restoreState(rec.capacity, rec.nearFullThreshold, rec.occupied);
    }
    if (!cardStates.empty()) cards_.restoreStates(cardStates);
    passes_ = std::move(restoredPasses);
    overflowMotorbikeToCar_ = data.overflowMotorbikeToCar;
    for (const Zone& z : zones_) monitor_.syncFrom(z);  // nạp xong không được báo giả
    sessions_ = std::move(restoredSessions);
    ledger_ = std::move(restoredLedger);
    reports_.restoreShiftStart(data.shiftStart);
    lastSnapshotSaveFailed_ = false;
    return true;
}

// ===== Phần Trần Hoàng Pho =====

std::optional<CashEntry> ParkingLot::makePassCashEntry(CashCategory category, const Money& amount,
                                                       const DateTime& at) const {
    if (amount.vnd() == 0) return std::nullopt;  // README 3.2: không tạo CashEntry cho khoản 0đ
    return CashEntry(ledger_.nextEntryId(), at, category, amount, false, std::nullopt);
}

const MonthlyPass& ParkingLot::registerMonthlyPass(const std::string& rawPlate) {
    const DateTime now = clock_.now();
    const std::string plate = LicensePlate(rawPlate).value();  // chuẩn hóa, ném nếu sai định dạng
    passes_.checkRegistrable(plate, now);
    const Money fee = fee_.monthlyFee();
    std::optional<CashEntry> cash = makePassCashEntry(CashCategory::MonthlyPassRegister, fee, now);

    storage_.appendEvent(now.toString() + "|PASS_REGISTER|" + plate + "|" + std::to_string(fee.vnd()));  // ném -> chưa đổi gì
    const MonthlyPass& pass = passes_.registerPass(plate, now);
    if (cash.has_value()) ledger_.record(std::move(*cash));
    persist();
    return pass;
}

const MonthlyPass& ParkingLot::renewMonthlyPass(const std::string& code) {
    const DateTime now = clock_.now();
    passes_.checkRenewable(code, now);
    const Money fee = fee_.monthlyFee();
    std::optional<CashEntry> cash = makePassCashEntry(CashCategory::MonthlyPassRenew, fee, now);

    storage_.appendEvent(now.toString() + "|PASS_RENEW|" + code + "|" + std::to_string(fee.vnd()));
    const MonthlyPass& pass = passes_.renewPass(code, now);
    if (cash.has_value()) ledger_.record(std::move(*cash));
    persist();
    return pass;
}

const MonthlyPass& ParkingLot::reportLostMonthlyPass(const std::string& code) {
    const DateTime now = clock_.now();
    passes_.checkLostReportable(code, now);
    const Money fee = fee_.lostCardPenalty() + fee_.reissueFee();
    std::optional<CashEntry> cash = makePassCashEntry(CashCategory::MonthlyPassLostFineAndReissue, fee, now);

    storage_.appendEvent(now.toString() + "|PASS_LOST|" + code + "|" + std::to_string(fee.vnd()));
    const MonthlyPass& fresh = passes_.reportLost(code, now);
    if (cash.has_value()) ledger_.record(std::move(*cash));
    persist();
    return fresh;
}

void ParkingLot::setOverflowMotorbikeToCar(bool enabled) {
    storage_.appendEvent(clock_.now().toString() + "|OVERFLOW|" + (enabled ? "1" : "0"));
    overflowMotorbikeToCar_ = enabled;
    persist();
}

void ParkingLot::changeZoneCapacity(ZoneKind kind, int newCapacity) {
    Zone& z = mutableZone(kind);
    const int oldCapacity = z.capacity();
    const int oldThreshold = z.nearFullThreshold();
    z.changeCapacity(newCapacity);  // ném -> Zone không đổi
    try {
        storage_.appendEvent(clock_.now().toString() + "|ZONE_CAPACITY|" + std::to_string(static_cast<int>(kind)) + "|" +
                             std::to_string(newCapacity));
    } catch (...) {
        z.reconfigure(oldCapacity, oldThreshold);  // hoàn tác: giá trị cũ luôn hợp lệ
        throw;
    }
    observeZone(kind);
    persist();
}

void ParkingLot::changeZoneThreshold(ZoneKind kind, int newThreshold) {
    Zone& z = mutableZone(kind);
    const int oldCapacity = z.capacity();
    const int oldThreshold = z.nearFullThreshold();
    z.changeThreshold(newThreshold);
    try {
        storage_.appendEvent(clock_.now().toString() + "|ZONE_THRESHOLD|" + std::to_string(static_cast<int>(kind)) + "|" +
                             std::to_string(newThreshold));
    } catch (...) {
        z.reconfigure(oldCapacity, oldThreshold);
        throw;
    }
    observeZone(kind);
    persist();
}

ZoneKind ParkingLot::chooseZone(VehicleType type) const {
    const ZoneKind home = static_cast<ZoneKind>(type);  // VehicleType và ZoneType cùng thứ tự Bicycle/Motorbike/Car
    if (zone(home).available() > 0) return home;
    if (type == VehicleType::Motorbike && overflowMotorbikeToCar_ && zone(ZoneKind::Car).available() > 0) {
        return ZoneKind::Car;
    }
    throw DomainError("Phân khu " + zoneName(home) + " đã hết chỗ");
}

void ParkingLot::occupyZone(ZoneKind kind) {
    Zone& z = mutableZone(kind);
    z.occupy();  // ném nếu đầy
    try {
        storage_.appendEvent(clock_.now().toString() + "|ZONE_OCCUPY|" + std::to_string(static_cast<int>(kind)));
    } catch (...) {
        z.release();
        throw;
    }
    observeZone(kind);
    persist();
}

void ParkingLot::releaseZone(ZoneKind kind) {
    Zone& z = mutableZone(kind);
    z.release();  // ném nếu không có xe
    try {
        storage_.appendEvent(clock_.now().toString() + "|ZONE_RELEASE|" + std::to_string(static_cast<int>(kind)));
    } catch (...) {
        z.occupy();
        throw;
    }
    observeZone(kind);
    persist();
}

void ParkingLot::observeZone(ZoneKind kind) { monitor_.observe(zone(kind), clock_.now()); }

}  // namespace parking
