#include "pmq/domain/scoped_lock.hpp"

#include <gtest/gtest.h>

namespace pmq::domain {
namespace {

class CountingLock final : public ILock {
public:
    void lock() override { ++locks; }
    void unlock() override { ++unlocks; }

    int locks = 0;
    int unlocks = 0;
};

TEST(ScopedLock, LocksOnConstructionAndUnlocksOnDestruction) {
    CountingLock lock;
    {
        ScopedLock guard(lock);
        EXPECT_EQ(lock.locks, 1);
        EXPECT_EQ(lock.unlocks, 0);
    }
    EXPECT_EQ(lock.locks, 1);
    EXPECT_EQ(lock.unlocks, 1);
}

TEST(ScopedLock, UnlocksWhenScopeExitsWithException) {
    CountingLock lock;
    try {
        ScopedLock guard(lock);
        throw 1;
    } catch (int) {
    }
    EXPECT_EQ(lock.unlocks, 1);
}

} // namespace
} // namespace pmq::domain
