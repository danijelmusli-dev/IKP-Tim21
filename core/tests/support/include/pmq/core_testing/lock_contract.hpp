#pragma once

// Zajednički ugovor za svaku ILock implementaciju.
// Upotreba: INSTANTIATE_TYPED_TEST_SUITE_P(Ime, LockContract, ::testing::Types<MojLock>);
// Proverava samo ono što dele std::mutex i CRITICAL_SECTION (bez rekurzivnog zaključavanja).

#include "pmq/domain/ports/lock.hpp"
#include "pmq/domain/scoped_lock.hpp"

#include <gtest/gtest.h>

#include <atomic>
#include <chrono>
#include <thread>
#include <vector>

namespace pmq::core_testing {

template <typename Lock> class LockContract : public ::testing::Test {
protected:
    Lock lock_;
};

TYPED_TEST_SUITE_P(LockContract);

TYPED_TEST_P(LockContract, IsAnILock) {
    domain::ILock& port = this->lock_;
    port.lock();
    port.unlock();
}

TYPED_TEST_P(LockContract, CanBeLockedRepeatedly) {
    for (int i = 0; i < 1000; ++i) {
        domain::ScopedLock guard(this->lock_);
    }
}

TYPED_TEST_P(LockContract, BlocksOtherThreadWhileHeld) {
    std::atomic<bool> acquired{false};
    this->lock_.lock();
    std::thread other([&] {
        domain::ScopedLock guard(this->lock_);
        acquired = true;
    });
    std::this_thread::sleep_for(std::chrono::milliseconds(50));
    EXPECT_FALSE(acquired);
    this->lock_.unlock();
    other.join();
    EXPECT_TRUE(acquired);
}

TYPED_TEST_P(LockContract, ProtectsSharedCounter) {
    constexpr int kThreads = 4;
    constexpr int kIncrements = 10000;
    long counter = 0;
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&] {
            for (int i = 0; i < kIncrements; ++i) {
                domain::ScopedLock guard(this->lock_);
                ++counter;
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    EXPECT_EQ(counter, static_cast<long>(kThreads) * kIncrements);
}

REGISTER_TYPED_TEST_SUITE_P(LockContract, IsAnILock, CanBeLockedRepeatedly,
                            BlocksOtherThreadWhileHeld, ProtectsSharedCounter);

} // namespace pmq::core_testing
