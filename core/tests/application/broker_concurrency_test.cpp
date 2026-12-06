#include "pmq/core_testing/broker_concurrency.hpp"
#include "pmq/core_testing/std_mutex_lock.hpp"

#include <gtest/gtest.h>

namespace pmq::core_testing {
namespace {

constexpr int kWriters = 10;
constexpr int kReaders = 5;
constexpr int kPerWriter = 500;

TEST(BrokerConcurrency, TenWritersFiveReadersLoseAndDuplicateNothing) {
    BrokerRig<StdMutexLock> rig;
    const ConcurrencyOutcome outcome =
        WritersAndReaders<StdMutexLock>(rig, kWriters, kPerWriter, kReaders).run();

    constexpr std::size_t kTotal = kWriters * kPerWriter;
    EXPECT_EQ(outcome.sent, kTotal);
    EXPECT_EQ(outcome.delivered, kTotal);
    EXPECT_EQ(outcome.duplicateIds, 0U);
    EXPECT_EQ(outcome.unknownPayloads, 0U);
    EXPECT_EQ(outcome.ackRejected, 0U);
    EXPECT_EQ(outcome.finalStatus.high, 0U);
    EXPECT_EQ(outcome.finalStatus.medium, 0U);
    EXPECT_EQ(outcome.finalStatus.low, 0U);
    EXPECT_EQ(outcome.finalStatus.inFlight, 0U);
}

TEST(BrokerConcurrency, ManyReadersOnFewMessagesNeverShareOne) {
    BrokerRig<StdMutexLock> rig;
    const ConcurrencyOutcome outcome = WritersAndReaders<StdMutexLock>(rig, 2, 20, 8).run();
    EXPECT_EQ(outcome.delivered, 40U);
    EXPECT_EQ(outcome.duplicateIds, 0U);
    EXPECT_EQ(outcome.finalStatus.inFlight, 0U);
}

} // namespace
} // namespace pmq::core_testing
