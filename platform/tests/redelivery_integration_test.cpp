#include "pmq/application/broker_service.hpp"
#include "pmq/core_testing/fake_clock.hpp"
#include "pmq/core_testing/sequential_id_generator.hpp"
#include "pmq/platform/critical_section_lock.hpp"
#include "pmq/platform/expiry_monitor.hpp"
#include "pmq/structures/chained_in_flight_map.hpp"
#include "pmq/structures/sorted_list_queue.hpp"

#include <gtest/gtest.h>

#include <chrono>
#include <thread>
#include <variant>

namespace pmq::platform {
namespace {

// ExpiryMonitor + BrokerService + pravi CriticalSectionLock; sat je lažan, pa se timeout od
// 30 s "preskače" bez čekanja, a nit ExpiryMonitor-a stvarno radi.
TEST(RedeliveryWin32, MonitorReturnsTimedOutMessageToReady) {
    CriticalSectionLock queueLock;
    CriticalSectionLock inFlightLock;
    structures::SortedListQueue queue(queueLock);
    structures::ChainedInFlightMap inFlight(inFlightLock);
    core_testing::FakeClock clock(1000);
    core_testing::SequentialIdGenerator ids;
    application::BrokerService broker(queue, inFlight, clock, ids);

    const auto id = std::get<contract::SendAccepted>(broker.send(2, "poruka")).id;
    ASSERT_TRUE(std::holds_alternative<contract::Delivery>(broker.receive(1)));
    ASSERT_EQ(broker.status().inFlight, 1U);

    ExpiryMonitor monitor([&] { broker.requeueExpired(); }, 5);
    clock.advance(application::BrokerService::kDefaultAckTimeout);

    const auto deadline = std::chrono::steady_clock::now() + std::chrono::seconds(5);
    while (broker.status().high == 0 && std::chrono::steady_clock::now() < deadline) {
        std::this_thread::sleep_for(std::chrono::milliseconds(2));
    }
    EXPECT_EQ(broker.status().high, 1U);
    EXPECT_EQ(broker.status().inFlight, 0U);
    const auto again = broker.receive(2);
    ASSERT_TRUE(std::holds_alternative<contract::Delivery>(again));
    EXPECT_EQ(std::get<contract::Delivery>(again).id, id);
}

} // namespace
} // namespace pmq::platform
