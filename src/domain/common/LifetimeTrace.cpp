#include "domain/common/LifetimeTrace.h"

#include <utility>

namespace parking {

namespace {
// Biến toàn cục duy nhất được phép (D3 2.7): chỉ giữ con trỏ sink, không giữ trạng thái nghiệp vụ.
LifetimeSink gSink = nullptr;
}  // namespace

void setLifetimeSink(LifetimeSink sink) noexcept { gSink = sink; }

void traceLifetime(const std::string& line) noexcept {
    if (gSink == nullptr) return;
    try {
        gSink(line);
    } catch (...) {
        // Log chỉ để quan sát: không để lỗi của sink lan vào nghiệp vụ.
    }
}

LifetimeTag::LifetimeTag(std::string typeName, std::string detail)
    : typeName_(std::move(typeName)), detail_(std::move(detail)) {
    traceLifetime("[CREATE] " + typeName_ + " " + detail_);
}

LifetimeTag::~LifetimeTag() {
    traceLifetime("[DESTROY] " + typeName_ + " " + detail_);
}

void LifetimeTag::note(const std::string& event, const std::string& detail) const {
    traceLifetime("[" + event + "] " + typeName_ + " " + detail);
}

}  // namespace parking
