#include "pmq/application/broker_service.hpp"
#include "pmq/core_testing/fake_clock.hpp"
#include "pmq/core_testing/sequential_id_generator.hpp"
#include "pmq/core_testing/std_mutex_lock.hpp"
#include "pmq/structures/chained_in_flight_map.hpp"
#include "pmq/structures/sorted_list_queue.hpp"

#include <gtest/gtest.h>

#include <string>
#include <variant>

namespace pmq::application {
namespace {

using contract::AckResult;
using contract::Delivery;
using contract::ErrorCode;
using contract::Priority;
using contract::QueueEmpty;
using contract::Rejected;
using contract::SendAccepted;

// Poslovni scenariji bez redelivery-ja, kroz IBrokerService (bez mreže).
class BrokerServiceTest : public ::testing::Test {
protected:
    core_testing::StdMutexLock queueLock_;
    core_testing::StdMutexLock inFlightLock_;
    structures::SortedListQueue queue_{queueLock_};
    structures::ChainedInFlightMap inFlight_{inFlightLock_};
    core_testing::FakeClock clock_{1000};
    core_testing::SequentialIdGenerator ids_;
    BrokerService broker_{queue_, inFlight_, clock_, ids_};

    contract::IBrokerService& service() { return broker_; }

    contract::MessageId sendOk(std::uint8_t priority, const std::string& payload) {
        return std::get<SendAccepted>(service().send(priority, payload)).id;
    }

    Delivery receiveOk(contract::ConsumerId consumer = 1) {
        return std::get<Delivery>(service().receive(consumer));
    }
};

TEST_F(BrokerServiceTest, SendWithoutPriorityIsAcceptedAsLow) {
    const auto accepted = std::get<SendAccepted>(service().send(255, "x"));
    EXPECT_EQ(accepted.priority, Priority::Low);
    EXPECT_EQ(service().status().low, 1U);
}

TEST_F(BrokerServiceTest, SendWithInvalidPriorityIsRejectedWithReason) {
    const auto result = service().send(5, "x");
    ASSERT_TRUE(std::holds_alternative<Rejected>(result));
    EXPECT_EQ(std::get<Rejected>(result).reason, ErrorCode::InvalidPriority);
    const contract::QueueStatus status = service().status();
    EXPECT_EQ(status.high + status.medium + status.low + status.inFlight, 0U);
}

TEST_F(BrokerServiceTest, SendWithEmptyPayloadIsRejectedWithReason) {
    const auto result = service().send(2, "");
    ASSERT_TRUE(std::holds_alternative<Rejected>(result));
    EXPECT_EQ(std::get<Rejected>(result).reason, ErrorCode::EmptyPayload);
    EXPECT_EQ(service().status().high, 0U);
}

TEST_F(BrokerServiceTest, ReceiveDeliversHighThenMediumThenLow) {
    const auto low = sendOk(0, "low");
    const auto high = sendOk(2, "high");
    const auto medium = sendOk(1, "medium");
    EXPECT_EQ(receiveOk().id, high);
    EXPECT_EQ(receiveOk().id, medium);
    EXPECT_EQ(receiveOk().id, low);
}

TEST_F(BrokerServiceTest, SamePriorityIsDeliveredInSendOrder) {
    const auto first = sendOk(1, "first");
    clock_.advance(10);
    const auto second = sendOk(1, "second");
    const auto third = sendOk(1, "third");
    EXPECT_EQ(receiveOk().id, first);
    EXPECT_EQ(receiveOk().id, second);
    EXPECT_EQ(receiveOk().id, third);
}

TEST_F(BrokerServiceTest, SamePriorityInSameMillisecondIsDeliveredInSendOrder) {
    const auto first = sendOk(2, "first");
    const auto second = sendOk(2, "second");
    EXPECT_EQ(receiveOk().id, first);
    EXPECT_EQ(receiveOk().id, second);
}

TEST_F(BrokerServiceTest, MessageIsDeletedOnlyAfterAck) {
    const auto id = sendOk(2, "x");
    const Delivery delivery = receiveOk();
    EXPECT_EQ(delivery.id, id);

    // Posle receive poruka je IN_FLIGHT, ne obrisana, i ne isporučuje se ponovo.
    EXPECT_EQ(service().status().inFlight, 1U);
    EXPECT_EQ(service().status().high, 0U);
    EXPECT_TRUE(std::holds_alternative<QueueEmpty>(service().receive(2)));

    EXPECT_TRUE(std::holds_alternative<std::monostate>(service().ack(id)));
    EXPECT_EQ(service().status().inFlight, 0U);
}

TEST_F(BrokerServiceTest, AckWithWrongIdIsRejectedAndKeepsMessageInFlight) {
    const auto id = sendOk(1, "x");
    receiveOk();
    const AckResult result = service().ack(id + 100);
    ASSERT_TRUE(std::holds_alternative<Rejected>(result));
    EXPECT_EQ(std::get<Rejected>(result).reason, ErrorCode::UnknownId);
    EXPECT_EQ(service().status().inFlight, 1U);
}

TEST_F(BrokerServiceTest, ReceiveOnEmptyQueueReturnsQueueEmpty) {
    EXPECT_TRUE(std::holds_alternative<QueueEmpty>(service().receive(1)));
}

TEST_F(BrokerServiceTest, StatusShowsReadyPerPriorityAndInFlight) {
    sendOk(2, "a");
    sendOk(1, "b");
    sendOk(1, "c");
    sendOk(0, "d");
    receiveOk();
    const contract::QueueStatus status = service().status();
    EXPECT_EQ(status.high, 0U);
    EXPECT_EQ(status.medium, 2U);
    EXPECT_EQ(status.low, 1U);
    EXPECT_EQ(status.inFlight, 1U);
}

TEST_F(BrokerServiceTest, DeliveryCarriesPayloadUnchanged) {
    const std::string payload("bin\0ary payload", 15);
    sendOk(1, payload);
    EXPECT_EQ(receiveOk().payload, payload);
}

} // namespace
} // namespace pmq::application
