#include "domain/ParkingLot.h"

#include "domain/common/DomainError.h"

#include <exception>
#include <memory>
#include <string>
#include <utility>

namespace parking {

ParkingLot::ParkingLot(IClock& clock, IStorage& storage, INotifier& notifier)
    : clock_(clock),
      storage_(storage),
      notifier_(notifier),
      sessions_(),
      ledger_(),
      reports_(sessions_, ledger_, clock_.now()),
      lastSnapshotSaveFailed_(false) {
    (void)notifier_;  // Sẽ được dùng bởi ZoneOccupancyMonitor khi Pho ghép YC4
}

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
    data.overflowMotorbikeToCar = false;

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

    // Mọi dữ liệu đều hợp lệ -> thay thế nguyên khối (không làm hỏng tham chiếu const& trong reports_).
    sessions_ = std::move(restoredSessions);
    ledger_ = std::move(restoredLedger);
    reports_.restoreShiftStart(data.shiftStart);
    lastSnapshotSaveFailed_ = false;
    return true;
}

}  // namespace parking
