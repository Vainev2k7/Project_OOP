#include "infrastructure/SystemClock.h"

#include <chrono>

namespace parking::infra {

DateTime SystemClock::now() const {
    using namespace std::chrono;
    return DateTime(duration_cast<seconds>(system_clock::now().time_since_epoch()).count());
}

}  // namespace parking::infra
