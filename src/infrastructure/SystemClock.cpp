// src/infra/SystemClock.cpp
#include "infrastructure/SystemClock.h"

#include <ctime>

namespace parking::infra {

DateTime SystemClock::now() const {
    const std::time_t t = std::time(nullptr);
    // shortcut: std::localtime dùng bộ đệm tĩnh, không an toàn đa luồng; ứng dụng console chạy 1 luồng nên đủ dùng.
    const std::tm local = *std::localtime(&t);   // copy ngay để không giữ con trỏ vào bộ đệm tĩnh
    return DateTime(local.tm_year + 1900, local.tm_mon + 1, local.tm_mday,
                    local.tm_hour, local.tm_min, local.tm_sec);
}

}  // namespace parking::infra