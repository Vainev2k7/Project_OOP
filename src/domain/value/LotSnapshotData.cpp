#include "domain/value/LotSnapshotData.h"

#include <cstddef>
#include <cstdint>
#include <stdexcept>
#include <string>
#include <vector>

namespace parking {

namespace {

std::int64_t parseInt64Strict(const std::string& s, const char* fieldName) {
    if (s.empty()) {
        throw DomainError(std::string("SnapshotCodec: trường rỗng: ") + fieldName);
    }
    std::size_t idx = 0;
    std::int64_t value = 0;
    try {
        value = std::stoll(s, &idx, 10);
    } catch (const std::exception&) {
        throw DomainError(std::string("SnapshotCodec: số nguyên không hợp lệ ở ") + fieldName);
    }
    if (idx != s.size()) {
        throw DomainError(std::string("SnapshotCodec: ký tự thừa ở ") + fieldName);
    }
    return value;
}

bool parseBoolStrict(const std::string& s, const char* fieldName) {
    if (s == "1") return true;
    if (s == "0") return false;
    throw DomainError(std::string("SnapshotCodec: giá trị boolean không hợp lệ ở ") + fieldName);
}

CashCategory parseCashCategory(const std::string& s) {
    const std::int64_t code = parseInt64Strict(s, "CashCategory");
    if (code < 0 || code > 5) {
        throw DomainError("SnapshotCodec: mã CashCategory nằm ngoài phạm vi");
    }
    return static_cast<CashCategory>(code);
}

ZoneType parseZoneType(const std::string& s) {
    const std::int64_t code = parseInt64Strict(s, "ZoneType");
    if (code < 0 || code > 2) {
        throw DomainError("SnapshotCodec: mã ZoneType nằm ngoài phạm vi");
    }
    return static_cast<ZoneType>(code);
}

ExitReason parseExitReason(const std::string& s) {
    const std::int64_t code = parseInt64Strict(s, "ExitReason");
    if (code < 0 || code > 3) {
        throw DomainError("SnapshotCodec: mã ExitReason nằm ngoài phạm vi");
    }
    return static_cast<ExitReason>(code);
}

int parseEnum(const std::string& s, int max, const char* fieldName) {
    const std::int64_t code = parseInt64Strict(s, fieldName);
    if (code < 0 || code > max) throw DomainError(std::string("SnapshotCodec: mã nằm ngoài phạm vi ở ") + fieldName);
    return static_cast<int>(code);
}

// Biểu phí: 9 trường version|xe đạp|xe máy|ô tô|thẻ tháng|qua đêm|phạt|cấp lại|giây đóng cổng
std::string encodeFee(const FeeScheduleSpec& f) {
    std::string out = std::to_string(f.version);
    for (const Money& m : {f.bicycleFee, f.motorbikeFee, f.carFee, f.monthlyFee, f.overnightFee, f.lostCardPenalty,
                           f.reissueFee}) {
        out += "|" + std::to_string(m.vnd());
    }
    return out + "|" + std::to_string(f.gateCloseTime.secondOfDay());
}

FeeScheduleSpec parseFee(const std::vector<std::string>& fields, std::size_t at) {
    FeeScheduleSpec f;
    f.version = static_cast<int>(parseInt64Strict(fields[at], "fee.version"));
    Money* money[] = {&f.bicycleFee, &f.motorbikeFee, &f.carFee, &f.monthlyFee,
                      &f.overnightFee, &f.lostCardPenalty, &f.reissueFee};
    for (std::size_t i = 0; i < 7; ++i) *money[i] = Money(parseInt64Strict(fields[at + 1 + i], "fee.amount"));
    const int close = parseEnum(fields[at + 8], 86399, "fee.gateClose");
    f.gateCloseTime = TimeOfDay(close / 3600, close / 60 % 60, close % 60);
    return f;
}

}  // namespace

std::string SnapshotCodec::escapeField(const std::string& raw) {
    std::string out;
    out.reserve(raw.size());
    for (char c : raw) {
        if (c == '\n' || c == '\r') {
            throw DomainError("SnapshotCodec: trường dữ liệu không được chứa ký tự xuống dòng");
        }
        if (c == '\\' || c == '|') {
            out.push_back('\\');
        }
        out.push_back(c);
    }
    return out;
}

std::string SnapshotCodec::unescapeField(const std::string& escaped) {
    std::string out;
    out.reserve(escaped.size());
    for (std::size_t i = 0; i < escaped.size(); ++i) {
        if (escaped[i] == '\\') {
            if (i + 1 >= escaped.size()) {
                throw DomainError("SnapshotCodec: ký tự thoát '\\' đứng lẻ cuối trường");
            }
            const char next = escaped[++i];
            if (next != '\\' && next != '|') {
                throw DomainError("SnapshotCodec: chuỗi thoát không hợp lệ trong bản chụp");
            }
            out.push_back(next);
        } else {
            out.push_back(escaped[i]);
        }
    }
    return out;
}

std::vector<std::string> SnapshotCodec::splitLine(const std::string& line) {
    std::vector<std::string> fields;
    std::string current;
    bool escaping = false;

    for (char c : line) {
        if (escaping) {
            if (c != '\\' && c != '|') {
                throw DomainError("SnapshotCodec: chuỗi thoát không hợp lệ trong dòng bản chụp");
            }
            current.push_back(c);
            escaping = false;
        } else if (c == '\\') {
            escaping = true;
        } else if (c == '|') {
            fields.push_back(current);
            current.clear();
        } else {
            current.push_back(c);
        }
    }

    if (escaping) {
        throw DomainError("SnapshotCodec: ký tự thoát '\\' chưa hoàn chỉnh ở cuối dòng");
    }
    fields.push_back(current);
    return fields;
}

std::string SnapshotCodec::serialize(const LotSnapshotData& data) {
    std::string out;
    out += "FORMAT|1\n";
    out += "SHIFT|" + std::to_string(data.shiftStart.epochSeconds()) + "|" +
           (data.overflowMotorbikeToCar ? "1" : "0") + "\n";

    out += "FEE|" + encodeFee(data.currentFee) + "\n";

    for (const auto& s : data.sessionRecords) {
        out += "SESSION|" + std::to_string(s.id) + "|" + std::to_string(static_cast<int>(s.vehicleType)) + "|" +
               std::to_string(static_cast<int>(s.zoneType)) + "|" + std::to_string(static_cast<int>(s.cardKind)) + "|" +
               escapeField(s.cardCode) + "|" + escapeField(s.plate) + "|" +
               std::to_string(s.entryTime.epochSeconds()) + "|" + encodeFee(s.fee) + "|" + escapeField(s.policyKey) +
               "|" + (s.closed ? "1" : "0");
        if (s.closed) {
            out += "|" + std::to_string(static_cast<int>(s.exitReason)) + "|" +
                   std::to_string(s.exitTime.epochSeconds()) + "|" + std::to_string(s.baseFee.vnd()) + "|" +
                   std::to_string(s.nights) + "|" + std::to_string(s.overnightFee.vnd()) + "|" +
                   std::to_string(s.penalty.vnd());
        }
        out += "\n";
    }

    for (const auto& c : data.cashRecords) {
        out += "CASH|" + std::to_string(c.entryId) + "|" +
               std::to_string(c.time.epochSeconds()) + "|" +
               std::to_string(static_cast<int>(c.category)) + "|" +
               std::to_string(c.amount.vnd()) + "|" +
               (c.collectedAtGate ? "1" : "0") + "|" +
               (c.sessionId.has_value() ? std::to_string(*c.sessionId) : "") + "\n";
    }

    for (const auto& z : data.zoneRecords) {
        out += "ZONE|" + std::to_string(static_cast<int>(z.type)) + "|" + std::to_string(z.capacity) + "|" +
               std::to_string(z.occupied) + "|" + std::to_string(z.nearFullThreshold) + "\n";
    }

    for (const auto& c : data.ticketCardRecords) {
        out += "CARD|" + escapeField(c.cardId) + "|" + std::to_string(static_cast<int>(c.state)) + "\n";
    }

    for (const auto& p : data.passRecords) {
        out += "PASS|" + escapeField(p.passId) + "|" + escapeField(p.plate) + "|" +
               std::to_string(p.validFrom.epochSeconds()) + "|" + std::to_string(p.validTo.epochSeconds()) + "|" +
               (p.active ? "1" : "0") + "\n";
    }

    for (const auto& h : data.holdRecords) {
        out += "HOLD|" + std::to_string(h.holdId) + "|" + std::to_string(h.sessionId) + "|" + escapeField(h.reason) +
               "|" + escapeField(h.createdBy) + "|" + std::to_string(h.placedAt.epochSeconds()) + "|" +
               (h.active ? "1" : "0") + "|" + escapeField(h.liftedBy) + "|" + escapeField(h.liftNote) + "|" +
               std::to_string(h.liftedAt.epochSeconds()) + "\n";
    }

    return out;
}

LotSnapshotData SnapshotCodec::deserialize(const std::string& text) {
    if (text.empty()) {
        throw DomainError("SnapshotCodec: nội dung bản chụp rỗng");
    }

    LotSnapshotData data;
    bool hasFormat = false;
    bool hasShift = false;

    std::size_t pos = 0;
    while (pos < text.size()) {
        std::size_t end = text.find('\n', pos);
        if (end == std::string::npos) {
            end = text.size();
        }
        std::string line = text.substr(pos, end - pos);
        if (!line.empty() && line.back() == '\r') {
            line.pop_back();
        }
        pos = (end < text.size()) ? (end + 1) : text.size();

        if (line.empty()) {
            continue;
        }

        const auto fields = splitLine(line);
        const std::string& tag = fields[0];

        if (tag == "FORMAT") {
            if (fields.size() != 2 || fields[1] != "1") {
                throw DomainError("SnapshotCodec: phiên bản FORMAT không hợp lệ");
            }
            hasFormat = true;
        } else if (tag == "SHIFT") {
            if (fields.size() != 3) {
                throw DomainError("SnapshotCodec: dòng SHIFT sai số lượng trường");
            }
            data.shiftStart = DateTime(parseInt64Strict(fields[1], "shiftStart"));
            data.overflowMotorbikeToCar = parseBoolStrict(fields[2], "overflowMotorbikeToCar");
            hasShift = true;
        } else if (tag == "FEE") {
            if (fields.size() != 10) {
                throw DomainError("SnapshotCodec: dòng FEE sai số lượng trường");
            }
            data.currentFee = parseFee(fields, 1);
        } else if (tag == "SESSION") {
            if (fields.size() != 19 && fields.size() != 25) {
                throw DomainError("SnapshotCodec: dòng SESSION sai số lượng trường");
            }
            SessionRecord rec;
            rec.id = parseInt64Strict(fields[1], "SessionRecord.id");
            rec.vehicleType = static_cast<VehicleType>(parseEnum(fields[2], 2, "VehicleType"));
            rec.zoneType = parseZoneType(fields[3]);
            rec.cardKind = static_cast<CardKind>(parseEnum(fields[4], 1, "CardKind"));
            rec.cardCode = fields[5];
            rec.plate = fields[6];
            rec.entryTime = DateTime(parseInt64Strict(fields[7], "SessionRecord.entryTime"));
            rec.fee = parseFee(fields, 8);
            rec.policyKey = fields[17];
            rec.closed = parseBoolStrict(fields[18], "SessionRecord.closed");
            if (rec.closed != (fields.size() == 25)) {
                throw DomainError("SnapshotCodec: dòng SESSION không khớp trạng thái đóng/mở");
            }
            if (rec.closed) {
                rec.exitReason = parseExitReason(fields[19]);
                rec.exitTime = DateTime(parseInt64Strict(fields[20], "SessionRecord.exitTime"));
                rec.baseFee = Money(parseInt64Strict(fields[21], "SessionRecord.baseFee"));
                rec.nights = static_cast<int>(parseInt64Strict(fields[22], "SessionRecord.nights"));
                rec.overnightFee = Money(parseInt64Strict(fields[23], "SessionRecord.overnightFee"));
                rec.penalty = Money(parseInt64Strict(fields[24], "SessionRecord.penalty"));
            }
            data.sessionRecords.push_back(rec);
        } else if (tag == "CASH") {
            if (fields.size() != 7) {
                throw DomainError("SnapshotCodec: dòng CASH sai số lượng trường");
            }
            CashRecord rec;
            rec.entryId = parseInt64Strict(fields[1], "CashRecord.entryId");
            rec.time = DateTime(parseInt64Strict(fields[2], "CashRecord.time"));
            rec.category = parseCashCategory(fields[3]);
            rec.amount = Money(parseInt64Strict(fields[4], "CashRecord.amount"));
            rec.collectedAtGate = parseBoolStrict(fields[5], "CashRecord.collectedAtGate");
            if (!fields[6].empty()) {
                rec.sessionId = parseInt64Strict(fields[6], "CashRecord.sessionId");
            }
            data.cashRecords.push_back(rec);
        } else if (tag == "ZONE") {
            if (fields.size() != 5) {
                throw DomainError("SnapshotCodec: dòng ZONE sai số lượng trường");
            }
            ZoneRecord rec;
            rec.type = parseZoneType(fields[1]);
            rec.capacity = static_cast<int>(parseInt64Strict(fields[2], "ZoneRecord.capacity"));
            rec.occupied = static_cast<int>(parseInt64Strict(fields[3], "ZoneRecord.occupied"));
            rec.nearFullThreshold = static_cast<int>(parseInt64Strict(fields[4], "ZoneRecord.nearFullThreshold"));
            data.zoneRecords.push_back(rec);
        } else if (tag == "CARD") {
            if (fields.size() != 3) {
                throw DomainError("SnapshotCodec: dòng CARD sai số lượng trường");
            }
            TicketCardRecord rec;
            rec.cardId = fields[1];
            const std::int64_t st = parseInt64Strict(fields[2], "TicketCardRecord.state");
            if (st < 0 || st > 2) {
                throw DomainError("SnapshotCodec: trạng thái thẻ lượt nằm ngoài phạm vi");
            }
            rec.state = static_cast<CardState>(st);
            data.ticketCardRecords.push_back(rec);
        } else if (tag == "PASS") {
            if (fields.size() != 6) {
                throw DomainError("SnapshotCodec: dòng PASS sai số lượng trường");
            }
            PassRecord rec;
            rec.passId = fields[1];
            rec.plate = fields[2];
            rec.validFrom = DateTime(parseInt64Strict(fields[3], "PassRecord.validFrom"));
            rec.validTo = DateTime(parseInt64Strict(fields[4], "PassRecord.validTo"));
            rec.active = parseBoolStrict(fields[5], "PassRecord.active");
            data.passRecords.push_back(rec);
        } else if (tag == "HOLD") {
            if (fields.size() != 10) {
                throw DomainError("SnapshotCodec: dòng HOLD sai số lượng trường");
            }
            HoldRecord rec;
            rec.holdId = parseInt64Strict(fields[1], "HoldRecord.holdId");
            rec.sessionId = parseInt64Strict(fields[2], "HoldRecord.sessionId");
            rec.reason = fields[3];  // đã được unescape bởi splitLine
            rec.createdBy = fields[4];
            rec.placedAt = DateTime(parseInt64Strict(fields[5], "HoldRecord.placedAt"));
            rec.active = parseBoolStrict(fields[6], "HoldRecord.active");
            rec.liftedBy = fields[7];
            rec.liftNote = fields[8];
            rec.liftedAt = DateTime(parseInt64Strict(fields[9], "HoldRecord.liftedAt"));
            data.holdRecords.push_back(rec);
        } else {
            throw DomainError("SnapshotCodec: loại bản ghi không xác định: " + tag);
        }
    }

    if (!hasFormat || !hasShift) {
        throw DomainError("SnapshotCodec: thiếu dòng tiêu đề FORMAT hoặc SHIFT bắt buộc");
    }

    return data;
}

}  // namespace parking
