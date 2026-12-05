#include "pmq/platform/win32_thread.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>

namespace pmq::platform {
namespace {

TEST(Win32Thread, RunsBodyAndJoinWaitsForIt) {
    std::atomic<int> runs{0};
    Win32Thread thread([&] { ++runs; });
    EXPECT_TRUE(thread.joinable());
    thread.join();
    EXPECT_FALSE(thread.joinable());
    EXPECT_EQ(runs, 1);
}

TEST(Win32Thread, DestructorJoins) {
    std::atomic<bool> finished{false};
    {
        Win32Thread thread([&] {
            std::this_thread::sleep_for(std::chrono::milliseconds(20));
            finished = true;
        });
    }
    EXPECT_TRUE(finished);
}

TEST(Win32Thread, SecondJoinIsNoOp) {
    Win32Thread thread([] {});
    thread.join();
    thread.join();
    EXPECT_FALSE(thread.joinable());
}

} // namespace
} // namespace pmq::platform
