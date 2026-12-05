#include "pmq/platform/tick_clock.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <thread>

namespace pmq::platform {
namespace {

TEST(TickClock, IsMonotonic) {
    TickClock clock;
    domain::Millis previous = clock.now();
    for (int i = 0; i < 1000; ++i) {
        const domain::Millis current = clock.now();
        EXPECT_GE(current, previous);
        previous = current;
    }
}

TEST(TickClock, AdvancesInMilliseconds) {
    TickClock clock;
    const domain::Millis before = clock.now();
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    const domain::Millis elapsed = clock.now() - before;
    // Rezolucija GetTickCount64 je ~15.6 ms, pa je donja granica labava.
    EXPECT_GE(elapsed, 30U);
    EXPECT_LT(elapsed, 5000U);
}

} // namespace
} // namespace pmq::platform
