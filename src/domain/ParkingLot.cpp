#include "domain/ParkingLot.h"

#include "domain/common/DomainError.h"
#include "domain/pricing/MonthlyPassPricingPolicy.h"
#include "domain/pricing/TicketPricingPolicy.h"
#include "domain/value/LicensePlate.h"

#include <exception>
#include <memory>
#include <string>
#include <utility>

#include <algorithm>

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

FeeScheduleSpec specOf(const FeeSchedule& f) {
    FeeScheduleSpec s;
    s.version = f.version();
    s.bicycleFee = f.ticketFeeFor(VehicleType::Bicycle);
    s.motorbikeFee = f.ticketFeeFor(VehicleType::Motorbike);
    s.carFee = f.ticketFeeFor(VehicleType::Car);
    s.monthlyFee = f.monthlyFee();
    s.overnightFee = f.overnightFee();
    s.lostCardPenalty = f.lostCardPenalty();
    s.reissueFee = f.reissueFee();
    s.gateCloseTime = f.gateCloseTime();
    return s;
}
}  // namespace

ParkingLot::ParkingLot(IClock& clock, IStorage& storage, INotifier& notifier)
    : clock_(clock),
      storage_(storage),
      notifier_(notifier),
      fee_(FeeScheduleSpec{}),
      passes_(),
      cards_(defaultTicketCodes()),
      zones_{{Zone(ZoneKind::Bicycle, kDefaultZoneCapacity, kDefaultNearFullThreshold),
              Zone(ZoneKind::Motorbike, kDefaultZoneCapacity, kDefaultNearFullThreshold),
              Zone(ZoneKind::Car, kDefaultZoneCapacity, kDefaultNearFullThreshold)}},
      sessions_(),
      holds_(),
      ledger_(),
      monitor_(notifier_),
      scanner_(sessions_),
      reports_(sessions_, ledger_, clock_.now()),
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

void ParkingLot::recordCashInternal(CashCategory category,
                                    const Money& amount,
                                    bool collectedAtGate,
                                    std::optional<SessionId> sessionId) {
    // Quy tắc README 3.2: Không tạo CashEntry cho khoản 0đ.
    if (amount.vnd() == 0) {
        return;
    }

    const DateTime at = clock_.now();
    // Khởi tạo và kiểm tra toàn bộ bất biến CashEntry TRƯỚC khi ghi log / ghi sổ (Strong Guarantee).
    CashEntry entry(ledger_.nextEntryId(), at, category, amount, collectedAtGate, sessionId);

    std::string eventLine =
        at.toString() + (collectedAtGate ? "|CASH_GATE|" : "|CASH_PASS|") +
        std::to_string(entry.entryId()) + "|" +
        std::to_string(static_cast<int>(category)) + "|" + std::to_string(amount.vnd());
    if (collectedAtGate) {
        eventLine += "|";
        if (sessionId.has_value()) {
            eventLine += std::to_string(*sessionId);
        }
    }
    storage_.appendEvent(eventLine);

    ledger_.record(std::move(entry));
    persist();
}

void ParkingLot::recordGateCash(CashCategory category,
                                const Money& amount,
                                std::optional<SessionId> sessionId) {
    recordCashInternal(category, amount, true, sessionId);
}

void ParkingLot::recordPassCash(CashCategory category, const Money& amount) {
    recordCashInternal(category, amount, false, std::nullopt);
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

    data.currentFee = specOf(fee_);
    for (const ParkingSession* p : sessions_.allSessions()) {
        SessionRecord rec;
        rec.id = p->id();
        rec.vehicleType = p->vehicleType();
        rec.zoneType = p->zoneType();
        rec.cardKind = p->cardKind();
        rec.cardCode = p->cardCode();
        rec.plate = p->plate().has_value() ? p->plate()->value() : std::string();
        rec.entryTime = p->entryTime();
        rec.fee = specOf(p->feeSnapshot());
        rec.policyKey = p->policyKey();
        if (!p->isOpen()) {
            const ExitQuote& q = *p->finalQuote();
            rec.closed = true;
            rec.exitReason = q.reason();
            rec.exitTime = q.quotedAt();
            rec.baseFee = q.baseFee();
            rec.nights = q.nights();
            rec.overnightFee = q.overnightFee();
            rec.penalty = q.penalty();
        }
        data.sessionRecords.push_back(rec);
    }
    for (const SecurityHold* h : holds_.allHolds()) {
        HoldRecord rec;
        rec.holdId = h->holdId();
        rec.sessionId = h->sessionId();
        rec.reason = h->reason();
        rec.createdBy = h->createdBy();
        rec.placedAt = h->createdAt();
        rec.active = h->isActive();
        if (!h->isActive()) {
            rec.liftedBy = h->liftInfo().liftedBy;
            rec.liftNote = h->liftInfo().liftNote;
            rec.liftedAt = h->liftInfo().liftedAt;
        }
        data.holdRecords.push_back(rec);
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

    // Lượt gửi dựng lại qua constructor (kiểm tra lại cam kết); cách tính tiền tạo lại theo key.
    const FeeSchedule restoredFee(data.currentFee);
    SessionRegistry restoredSessions;
    std::array<int, kZoneCount> openInZone{0, 0, 0};
    std::size_t openTickets = 0;
    for (const auto& rec : data.sessionRecords) {
        std::optional<LicensePlate> plate;
        if (!rec.plate.empty()) plate.emplace(rec.plate);
        auto session = std::make_unique<ParkingSession>(
            rec.id, rec.vehicleType, rec.zoneType, rec.cardKind, rec.cardCode, std::move(plate), rec.entryTime,
            FeeSchedule(rec.fee), makePricingPolicy(rec.policyKey, restoredPasses.find(rec.cardCode)));
        if (rec.closed) {
            session->restoreClosed(ExitQuote(rec.id, rec.exitReason, rec.exitTime,
                                             ExitCharges{rec.baseFee, rec.nights, rec.overnightFee, rec.penalty}));
        } else {
            ++openInZone[static_cast<std::size_t>(rec.zoneType)];
            if (cards_.contains(rec.cardCode)) {
                const bool inUse = std::any_of(cardStates.begin(), cardStates.end(), [&](const auto& c) {
                    return c.first == rec.cardCode && c.second == CardState::InUse;
                });
                if (!inUse) throw DomainError("ParkingLot::loadFromStorage: thẻ của lượt đang mở không ở trạng thái InUse");
                ++openTickets;
            }
        }
        restoredSessions.addRestored(std::move(session));
    }

    // Cam kết của bãi: số chỗ đang chiếm và thẻ InUse phải khớp các lượt đang mở.
    std::array<int, kZoneCount> occupiedInSnapshot{0, 0, 0};
    for (const auto& rec : data.zoneRecords) occupiedInSnapshot[static_cast<std::size_t>(rec.type)] = rec.occupied;
    if (occupiedInSnapshot != openInZone) {
        throw DomainError("ParkingLot::loadFromStorage: số xe trong phân khu không khớp các lượt đang mở");
    }
    const auto inUseCount = std::count_if(cardStates.begin(), cardStates.end(),
                                          [](const auto& c) { return c.second == CardState::InUse; });
    if (static_cast<std::size_t>(inUseCount) != openTickets) {
        throw DomainError("ParkingLot::loadFromStorage: thẻ InUse không khớp các lượt đang mở");
    }

    HoldRegistry restoredHolds;
    for (const auto& rec : data.holdRecords) {
        if (restoredSessions.findById(rec.sessionId) == nullptr) {
            throw DomainError("ParkingLot::loadFromStorage: lệnh tạm giữ trỏ tới lượt không tồn tại");
        }
        auto hold = std::make_unique<SecurityHold>(rec.holdId, rec.sessionId, rec.reason, rec.createdBy, rec.placedAt);
        if (!rec.active) hold->lift(rec.liftedBy, rec.liftNote, rec.liftedAt);
        restoredHolds.restoreHold(std::move(hold));
    }

    // Mọi dữ liệu đều hợp lệ -> thay thế nguyên khối (không làm hỏng tham chiếu const& trong reports_).
    for (const auto& rec : data.zoneRecords) {
        mutableZone(rec.type).restoreState(rec.capacity, rec.nearFullThreshold, rec.occupied);
    }
    if (!cardStates.empty()) cards_.restoreStates(cardStates);
    sessions_ = std::move(restoredSessions);  // trước passes_: hủy cách tính tiền cũ đang quan sát thẻ cũ
    passes_ = std::move(restoredPasses);
    holds_ = std::move(restoredHolds);
    fee_ = restoredFee;
    overflowMotorbikeToCar_ = data.overflowMotorbikeToCar;
    for (const Zone& z : zones_) monitor_.syncFrom(z);  // nạp xong không được báo giả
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

void ParkingLot::observeZone(ZoneKind kind) { monitor_.observe(zone(kind), clock_.now()); }

// ===== Phần Nguyễn Văn Thiện Quý: luồng cổng & tạm giữ =====
// Mẫu ghi (D3 §2.4): kiểm tra -> chuẩn bị -> appendEvent (điểm cam kết) -> đổi bộ nhớ -> lưu bản chụp -> thông báo.

std::unique_ptr<const IPricingPolicy> ParkingLot::makePricingPolicy(const std::string& key, const MonthlyPass* pass) {
    if (key == "ticket") return std::make_unique<TicketPricingPolicy>();
    if (key == "monthly_pass" && pass != nullptr) return std::make_unique<MonthlyPassPricingPolicy>(*pass);
    throw DomainError("Không tạo được cách tính tiền: " + key);
}

const ParkingSession& ParkingLot::enterVehicle(VehicleType type, const std::string& rawPlate,
                                               const std::string& passCode) {
    const DateTime now = clock_.now();
    if (!fee_.isEntryAllowed(now)) throw DomainError("Đã quá giờ nhận xe vào bãi.");

    std::optional<LicensePlate> plate;
    if (!trimCopy(rawPlate).empty()) plate.emplace(rawPlate);
    if (plate.has_value() && sessions_.findOpenByPlate(*plate) != nullptr) {
        throw DomainError("Biển số này đang có lượt gửi mở trong bãi.");
    }

    CardKind kind = CardKind::Ticket;
    std::string card;
    const MonthlyPass* pass = nullptr;
    if (passCode.empty()) {
        for (const auto& st : cards_.states()) {
            if (st.second == CardState::Available) {
                card = st.first;
                break;
            }
        }
        if (card.empty()) throw DomainError("Kho thẻ lượt đã hết thẻ.");
    } else {
        pass = passes_.find(passCode);
        if (pass == nullptr) throw DomainError("Không có thẻ tháng " + passCode);
        if (!pass->isActive()) throw DomainError("Thẻ tháng " + passCode + " đã bị khóa.");
        if (!pass->covers(now)) throw DomainError("Thẻ tháng " + passCode + " không còn hạn.");
        if (!plate.has_value() || plate->value() != pass->plate()) {
            throw DomainError("Biển số không khớp thẻ tháng.");
        }
        kind = CardKind::MonthlyPass;
        card = passCode;
        if (sessions_.findOpenByCard(kind, card) != nullptr) throw DomainError("Thẻ này đang có lượt gửi mở.");
    }

    const ZoneKind zoneKind = chooseZone(type);  // ném nếu hết chỗ
    auto session = std::make_unique<ParkingSession>(
        sessions_.nextId(), type, zoneKind, kind, card, std::move(plate), now, fee_,
        makePricingPolicy(pass != nullptr ? "monthly_pass" : "ticket", pass));
    const ParkingSession& created = *session;

    storage_.appendEvent(now.toString() + "|ENTRY|" + std::to_string(created.id()) + "|" + card);
    sessions_.addOpen(std::move(session));
    if (cards_.contains(card)) cards_.acquireSpecific(card);
    mutableZone(zoneKind).occupy();
    persist();
    observeZone(zoneKind);
    return created;
}

const ParkingSession& ParkingLot::requireOpenSession(CardKind kind, const std::string& cardCode) const {
    const ParkingSession* s = sessions_.findOpenByCard(kind, cardCode);
    if (s == nullptr) throw DomainError("Không có lượt gửi đang mở với mã thẻ " + cardCode);
    return *s;
}

void ParkingLot::requireNotHeld(SessionId sessionId) const {
    if (const SecurityHold* h = holds_.activeHoldOf(sessionId)) {
        throw DomainError("Xe đang bị tạm giữ: " + h->reason());
    }
}

ExitQuote ParkingLot::quoteNormalExit(CardKind cardKind, const std::string& cardCode, const std::string& plate) const {
    const ParkingSession& s = requireOpenSession(cardKind, cardCode);
    if (s.plate().has_value() && (trimCopy(plate).empty() || LicensePlate(plate) != *s.plate())) {
        throw DomainError("Biển số không khớp với lượt gửi.");
    }
    const MonthlyPass* pass = passes_.find(s.cardCode());
    if (pass != nullptr && !pass->isActive()) {
        throw DomainError("Thẻ tháng đã bị khóa; dùng lối ra ngoại lệ mất thẻ.");
    }
    requireNotHeld(s.id());
    return s.quoteAt(clock_.now(), ExitReason::Normal);
}

ExitQuote ParkingLot::quoteExceptionExit(ExitReason reason, CardKind cardKind, const std::string& cardCode,
                                         const std::string& plate) const {
    if (reason == ExitReason::Normal) throw DomainError("Ra bình thường không phải lối ra ngoại lệ.");
    const ParkingSession* s = nullptr;
    if (cardCode.empty()) {
        s = sessions_.findOpenByPlate(LicensePlate(plate));
        if (s == nullptr) throw DomainError("Không có lượt gửi đang mở với biển số " + plate);
    } else {
        s = &requireOpenSession(cardKind, cardCode);
    }
    if (reason == ExitReason::PlateTypo) {
        if (!s->plate().has_value()) throw DomainError("Lượt gửi không có biển số để sửa nhầm.");
    } else if (s->plate().has_value() && (trimCopy(plate).empty() || LicensePlate(plate) != *s->plate())) {
        throw DomainError("Biển số không khớp với lượt gửi.");
    }
    const MonthlyPass* pass = passes_.find(s->cardCode());
    if (reason == ExitReason::LostMonthlyPassInLot && (pass == nullptr || pass->isActive())) {
        throw DomainError("Chỉ áp dụng cho lượt dùng thẻ tháng đã báo mất.");
    }
    requireNotHeld(s->id());
    return s->quoteAt(clock_.now(), reason);
}

void ParkingLot::confirmExit(const ExitQuote& quote) {
    const DateTime now = clock_.now();
    const ParkingSession* s = sessions_.findById(quote.sessionId());
    if (s == nullptr || !s->isOpen()) throw DomainError("Lượt gửi không còn mở; hãy báo giá lại.");
    requireNotHeld(s->id());
    const MonthlyPass* pass = passes_.find(s->cardCode());
    if (quote.reason() == ExitReason::Normal && pass != nullptr && !pass->isActive()) {
        throw DomainError("Thẻ tháng vừa bị khóa; hãy báo giá lại.");
    }
    const ExitQuote fresh = s->quoteAt(now, quote.reason());
    if (!fresh.sameChargesAs(quote)) throw DomainError("Số tiền đã thay đổi; hãy báo giá lại.");

    std::vector<CashEntry> cash;
    long long entryId = ledger_.nextEntryId();
    const auto addCash = [&](CashCategory category, const Money& amount) {
        if (amount.vnd() > 0) cash.emplace_back(entryId++, now, category, amount, true, s->id());
    };
    addCash(CashCategory::TicketFee, fresh.baseFee());
    addCash(CashCategory::OvernightFee, fresh.overnightFee());
    addCash(CashCategory::LostTicketFine, fresh.penalty());

    const SessionId id = s->id();
    const std::string card = s->cardCode();
    const ZoneKind zoneKind = s->zoneType();
    storage_.appendEvent(now.toString() + "|EXIT|" + std::to_string(id) + "|" +
                         std::to_string(static_cast<int>(fresh.reason())) + "|" + std::to_string(fresh.total().vnd()));
    sessions_.close(id, fresh);
    if (cards_.contains(card)) {  // chỉ thẻ lượt nằm trong kho
        if (fresh.reason() == ExitReason::LostTicketCard) {
            cards_.invalidate(card);
        } else {
            cards_.release(card);
        }
    }
    mutableZone(zoneKind).release();
    for (CashEntry& e : cash) ledger_.record(std::move(e));
    persist();
    observeZone(zoneKind);
}

void ParkingLot::placeHold(SessionId sessionId, const std::string& reason, const std::string& createdBy) {
    const DateTime now = clock_.now();
    if (!sessions_.isOpen(sessionId)) throw DomainError("Chỉ lập lệnh tạm giữ cho lượt đang mở.");
    if (holds_.hasActiveHold(sessionId)) throw DomainError("Lượt gửi đã có lệnh tạm giữ.");
    if (trimCopy(reason).empty() || trimCopy(createdBy).empty()) {
        throw DomainError("Lý do và người lập lệnh không được rỗng.");
    }
    storage_.appendEvent(now.toString() + "|HOLD|" + std::to_string(sessionId));
    holds_.placeHold(sessionId, reason, createdBy, now);
    persist();
}

void ParkingLot::liftHold(SessionId sessionId, const std::string& liftedBy, const std::string& note) {
    const DateTime now = clock_.now();
    const SecurityHold* h = holds_.activeHoldOf(sessionId);
    if (h == nullptr) throw DomainError("Lượt gửi không có lệnh tạm giữ đang hiệu lực.");
    if (trimCopy(liftedBy).empty() || trimCopy(note).empty() || now < h->createdAt()) {
        throw DomainError("Cần người gỡ, ghi chú và thời điểm gỡ hợp lệ.");
    }
    storage_.appendEvent(now.toString() + "|LIFT_HOLD|" + std::to_string(sessionId));
    holds_.liftHold(sessionId, liftedBy, note, now);
    persist();
}

// ===== Phần Trần Gia Huy =====

void ParkingLot::updateFeeSchedule(const FeeScheduleSpec& spec) {
    FeeScheduleSpec next = spec;
    next.version = fee_.version() + 1;
    const FeeSchedule updated(next);
    storage_.appendEvent(clock_.now().toString() + "|FEE|" + std::to_string(updated.version()));
    fee_ = updated;  // lượt đang gửi giữ bản sao biểu phí cũ
    persist();
}

Money ParkingLot::currentFee(SessionId sessionId) const {
    const ParkingSession* s = sessions_.findById(sessionId);
    if (s == nullptr || !s->isOpen()) throw DomainError("Lượt gửi không còn mở.");
    return s->quoteAt(clock_.now(), ExitReason::Normal).total();
}

}  // namespace parking
