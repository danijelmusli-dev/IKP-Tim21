#include "pmq/platform/expiry_monitor.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

namespace pmq::platform {
namespace {

using Clock = std::chrono::steady_clock;

// Čeka uslov najviše maxWait; testovi ne zavise od tačnog rasporeda niti.
template <typename Condition>
bool waitUntil(Condition condition, std::chrono::milliseconds maxWait) {
    const auto deadline = Clock::now() + maxWait;
    while (Clock::now() < deadline) {
        if (condition()) {
            return true;
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    return condition();
}

TEST(ExpiryMonitor, CallsTickRepeatedly) {
    std::atomic<int> ticks{0};
    ExpiryMonitor monitor([&] { ++ticks; }, 5);
    EXPECT_TRUE(waitUntil([&] { return ticks >= 3; }, std::chrono::seconds(5)));
}

TEST(ExpiryMonitor, DoesNotTickBeforeFirstPeriodElapses) {
    std::atomic<int> ticks{0};
    {
        ExpiryMonitor monitor([&] { ++ticks; }, 60000);
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    EXPECT_EQ(ticks, 0);
}

TEST(ExpiryMonitor, DestructorWakesThreadWithoutWaitingForPeriod) {
    const auto start = Clock::now();
    {
        ExpiryMonitor monitor([] {}, 60000);
    }
    EXPECT_LT(Clock::now() - start, std::chrono::seconds(5));
}

TEST(ExpiryMonitor, NoTickAfterStop) {
    std::atomic<int> ticks{0};
    ExpiryMonitor monitor([&] { ++ticks; }, 5);
    ASSERT_TRUE(waitUntil([&] { return ticks >= 1; }, std::chrono::seconds(5)));
    monitor.stop();
    const int atStop = ticks;
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_EQ(ticks, atStop);
}

TEST(ExpiryMonitor, SecondStopIsNoOp) {
    ExpiryMonitor monitor([] {}, 5);
    monitor.stop();
    monitor.stop();
}

} // namespace
} // namespace pmq::platform
