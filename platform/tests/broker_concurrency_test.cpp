#include "pmq/core_testing/broker_concurrency.hpp"
#include "pmq/platform/critical_section_lock.hpp"

#include <gtest/gtest.h>

namespace pmq::platform {
namespace {

using core_testing::BrokerRig;
using core_testing::ConcurrencyOutcome;
using core_testing::WritersAndReaders;

// Isti scenarij kao u core testovima, ali sa pravim CRITICAL_SECTION lock-om.
TEST(BrokerConcurrencyWin32, TenWritersFiveReadersLoseAndDuplicateNothing) {
    BrokerRig<CriticalSectionLock> rig;
    const ConcurrencyOutcome outcome =
        WritersAndReaders<CriticalSectionLock>(rig, 10, 500, 5).run();

    EXPECT_EQ(outcome.sent, 5000U);
    EXPECT_EQ(outcome.delivered, 5000U);
    EXPECT_EQ(outcome.duplicateIds, 0U);
    EXPECT_EQ(outcome.unknownPayloads, 0U);
    EXPECT_EQ(outcome.ackRejected, 0U);
    EXPECT_EQ(outcome.finalStatus.inFlight, 0U);
    EXPECT_EQ(outcome.finalStatus.high + outcome.finalStatus.medium + outcome.finalStatus.low, 0U);
}

} // namespace
} // namespace pmq::platform
