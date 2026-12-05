#include "pmq/platform/tick_clock.hpp"

#include "pmq/platform/win32.hpp"

namespace pmq::platform {

domain::Millis TickClock::now() const {
    return static_cast<domain::Millis>(::GetTickCount64());
}

} // namespace pmq::platform
