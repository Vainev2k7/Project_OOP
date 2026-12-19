#ifndef PARKING_DOMAIN_LIFETIMETRACE_H
#define PARKING_DOMAIN_LIFETIMETRACE_H

#include <functional>
#include <string>
#include <utility>

namespace parking {

// Nhật ký vòng đời (MC2 - Pho). Domain KHÔNG in ra màn hình/tệp: chỉ đẩy dòng log vào "sink"
// do bên ngoài (main/test) cài đặt. Chưa cài sink -> không làm gì.
class LifetimeTrace {
public:
    using Sink = std::function<void(const std::string&)>;

    static void setSink(Sink sink) { sinkRef() = std::move(sink); }
    static void clearSink() { sinkRef() = nullptr; }

    // Không bao giờ ném (được gọi từ destructor).
    static void log(const std::string& line) noexcept {
        try {
            if (sinkRef()) sinkRef()(line);
        } catch (...) {
        }
    }

private:
    static Sink& sinkRef() {
        static Sink sink;
        return sink;
    }
};

// CAM KẾT: ghi đúng 1 dòng [CREATE] khi tạo và 1 dòng [DESTROY] khi hủy.
// Ngoại lệ có lý do của Rule of Zero: có destructor tự viết, cấm copy/move
// (sao chép sẽ ghi [DESTROY] hai lần cho một đối tượng).
class LifetimeTag {
public:
    LifetimeTag(std::string kind, std::string id) : kind_(std::move(kind)), id_(std::move(id)) {
        LifetimeTrace::log("[CREATE] " + kind_ + " " + id_);
    }
    ~LifetimeTag() { LifetimeTrace::log("[DESTROY] " + kind_ + " " + id_); }

    LifetimeTag(const LifetimeTag&) = delete;
    LifetimeTag& operator=(const LifetimeTag&) = delete;
    LifetimeTag(LifetimeTag&&) = delete;
    LifetimeTag& operator=(LifetimeTag&&) = delete;

private:
    std::string kind_;
    std::string id_;
};

}  // namespace parking

#endif
