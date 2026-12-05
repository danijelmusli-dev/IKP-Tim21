#include "pmq/platform/atomic_id_generator.hpp"

#include <gtest/gtest.h>

#include <set>
#include <thread>
#include <vector>

namespace pmq::platform {
namespace {

TEST(AtomicIdGenerator, StartsAtOneAndIncrements) {
    AtomicIdGenerator ids;
    EXPECT_EQ(ids.next(), 1U);
    EXPECT_EQ(ids.next(), 2U);
    EXPECT_EQ(ids.next(), 3U);
}

TEST(AtomicIdGenerator, IdsAreUniqueAcrossThreads) {
    constexpr int kThreads = 4;
    constexpr int kPerThread = 1000;
    AtomicIdGenerator ids;
    std::vector<std::vector<domain::MessageId>> perThread(kThreads);
    std::vector<std::thread> threads;
    for (int t = 0; t < kThreads; ++t) {
        threads.emplace_back([&ids, &out = perThread[t]] {
            for (int i = 0; i < kPerThread; ++i) {
                out.push_back(ids.next());
            }
        });
    }
    for (auto& thread : threads) {
        thread.join();
    }
    std::set<domain::MessageId> unique;
    for (const auto& batch : perThread) {
        unique.insert(batch.begin(), batch.end());
    }
    EXPECT_EQ(unique.size(), static_cast<std::size_t>(kThreads) * kPerThread);
    EXPECT_EQ(*unique.rbegin(), static_cast<domain::MessageId>(kThreads * kPerThread));
}

} // namespace
} // namespace pmq::platform
