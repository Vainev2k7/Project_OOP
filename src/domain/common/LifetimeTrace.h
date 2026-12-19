#ifndef PARKING_DOMAIN_LIFETIME_TRACE_H
#define PARKING_DOMAIN_LIFETIME_TRACE_H

#include <string>

namespace parking {

// Domain không được dùng <iostream>: log vòng đời đi qua một sink do main()/test gắn vào.
using LifetimeSink = void (*)(const std::string& line);
void setLifetimeSink(LifetimeSink sink) noexcept;      // nullptr = tắt log (mặc định)
void traceLifetime(const std::string& line) noexcept;  // không làm gì nếu chưa có sink

// Thẻ ghi vòng đời: đặt làm thành viên CUỐI của class cần log.
// Constructor in "[CREATE] ...", destructor in "[DESTROY] ...".
// CAM KẾT: không copy, không move; destructor noexcept, không ném lỗi.
class LifetimeTag {
public:
    LifetimeTag(std::string typeName, std::string detail);
    ~LifetimeTag();
    LifetimeTag(const LifetimeTag&) = delete;
    LifetimeTag& operator=(const LifetimeTag&) = delete;

    void note(const std::string& event, const std::string& detail) const;  // "[LOCK ] ...", "[CLOSE] ..."

private:
    std::string typeName_;
    std::string detail_;
};

}  // namespace parking

#endif  // PARKING_DOMAIN_LIFETIME_TRACE_H
