#include "pmq/application/ack_message.hpp"
#include "pmq/application/get_queue_status.hpp"
#include "pmq/application/receive_message.hpp"
#include "pmq/application/send_message.hpp"
#include "pmq/core_testing/fake_clock.hpp"
#include "pmq/core_testing/sequential_id_generator.hpp"
#include "pmq/core_testing/std_mutex_lock.hpp"
#include "pmq/structures/chained_in_flight_map.hpp"
#include "pmq/structures/sorted_list_queue.hpp"

#include <gtest/gtest.h>

#include <variant>

namespace pmq::application {
namespace {

using contract::Priority;
using contract::Rejected;

class UseCasesTest : public ::testing::Test {
protected:
    core_testing::StdMutexLock queueLock_;
    core_testing::StdMutexLock inFlightLock_;
    structures::SortedListQueue queue_{queueLock_};
    structures::ChainedInFlightMap inFlight_{inFlightLock_};
    core_testing::FakeClock clock_{1000};
    core_testing::SequentialIdGenerator ids_;

    SendMessage send_{queue_, clock_, ids_};
    ReceiveMessage receive_{queue_, inFlight_, clock_};
    AckMessage ack_{inFlight_};
    GetQueueStatus status_{queue_, inFlight_};
};

TEST_F(UseCasesTest, SendAssignsIncreasingIdsAndReturnsPriority) {
    const auto first = std::get<contract::SendAccepted>(send_.execute(2, "a"));
    const auto second = std::get<contract::SendAccepted>(send_.execute(0, "b"));
    EXPECT_EQ(first.id, 1U);
    EXPECT_EQ(first.priority, Priority::High);
    EXPECT_EQ(second.id, 2U);
    EXPECT_EQ(second.priority, Priority::Low);
}

TEST_F(UseCasesTest, SendWithNotSpecifiedPriorityBecomesLow) {
    const auto accepted = std::get<contract::SendAccepted>(send_.execute(255, "a"));
    EXPECT_EQ(accepted.priority, Priority::Low);
    EXPECT_EQ(queue_.counts().low, 1U);
}

TEST_F(UseCasesTest, SendRejectsInvalidPriorityAndStoresNothing) {
    const auto result = send_.execute(3, "a");
    ASSERT_TRUE(std::holds_alternative<Rejected>(result));
    EXPECT_EQ(std::get<Rejected>(result).reason, contract::ErrorCode::InvalidPriority);
    EXPECT_EQ(queue_.counts().low + queue_.counts().medium + queue_.counts().high, 0U);
}

TEST_F(UseCasesTest, SendRejectsEmptyPayloadAndStoresNothing) {
    const auto result = send_.execute(1, "");
    ASSERT_TRUE(std::holds_alternative<Rejected>(result));
    EXPECT_EQ(std::get<Rejected>(result).reason, contract::ErrorCode::EmptyPayload);
    EXPECT_EQ(queue_.counts().medium, 0U);
}

TEST_F(UseCasesTest, SendReportsInvalidPriorityBeforeEmptyPayload) {
    const auto result = send_.execute(7, "");
    EXPECT_EQ(std::get<Rejected>(result).reason, contract::ErrorCode::InvalidPriority);
}

TEST_F(UseCasesTest, SendRejectedDoesNotConsumeAnId) {
    send_.execute(9, "a");
    send_.execute(1, "");
    EXPECT_EQ(std::get<contract::SendAccepted>(send_.execute(1, "ok")).id, 1U);
}

TEST_F(UseCasesTest, SendStampsSentAtFromClock) {
    send_.execute(1, "a");
    clock_.set(5000);
    send_.execute(1, "b");
    auto first = queue_.pop();
    auto second = queue_.pop();
    EXPECT_EQ(first->sentAt(), 1000U);
    EXPECT_EQ(second->sentAt(), 5000U);
    EXPECT_EQ(first->seq(), 1U);
    EXPECT_EQ(second->seq(), 2U);
}

TEST_F(UseCasesTest, ReceiveOnEmptyQueueReturnsQueueEmpty) {
    EXPECT_TRUE(std::holds_alternative<contract::QueueEmpty>(receive_.execute(1)));
    EXPECT_EQ(inFlight_.count(), 0U);
}

TEST_F(UseCasesTest, ReceiveMovesMessageToInFlightWithConsumerAndDeliveredAt) {
    send_.execute(2, "hello");
    clock_.set(2500);
    const auto delivery = std::get<contract::Delivery>(receive_.execute(42));
    EXPECT_EQ(delivery.id, 1U);
    EXPECT_EQ(delivery.priority, Priority::High);
    EXPECT_EQ(delivery.payload, "hello");

    EXPECT_EQ(queue_.counts().high, 0U);
    EXPECT_EQ(inFlight_.count(), 1U);
    auto held = inFlight_.take(1);
    ASSERT_NE(held, nullptr);
    EXPECT_EQ(held->state(), domain::MessageState::InFlight);
    EXPECT_EQ(held->consumer(), 42U);
    EXPECT_EQ(held->deliveredAt(), 2500U);
    EXPECT_EQ(held->payload(), "hello");
}

TEST_F(UseCasesTest, AckDeletesInFlightMessage) {
    send_.execute(1, "a");
    receive_.execute(1);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(ack_.execute(1)));
    EXPECT_EQ(inFlight_.count(), 0U);
}

TEST_F(UseCasesTest, AckOfUnknownIdIsRejected) {
    const auto result = ack_.execute(99);
    ASSERT_TRUE(std::holds_alternative<Rejected>(result));
    EXPECT_EQ(std::get<Rejected>(result).reason, contract::ErrorCode::UnknownId);
}

TEST_F(UseCasesTest, AckOfReadyMessageIsRejectedAndMessageStaysReady) {
    send_.execute(1, "a");
    EXPECT_TRUE(std::holds_alternative<Rejected>(ack_.execute(1)));
    EXPECT_EQ(queue_.counts().medium, 1U);
}

TEST_F(UseCasesTest, SecondAckOfSameIdIsRejected) {
    send_.execute(1, "a");
    receive_.execute(1);
    ack_.execute(1);
    EXPECT_TRUE(std::holds_alternative<Rejected>(ack_.execute(1)));
}

TEST_F(UseCasesTest, StatusCountsReadyPerPriorityAndInFlight) {
    send_.execute(2, "a");
    send_.execute(2, "b");
    send_.execute(1, "c");
    send_.execute(0, "d");
    receive_.execute(1);
    const contract::QueueStatus status = status_.execute();
    EXPECT_EQ(status.high, 1U);
    EXPECT_EQ(status.medium, 1U);
    EXPECT_EQ(status.low, 1U);
    EXPECT_EQ(status.inFlight, 1U);
}

} // namespace
} // namespace pmq::application
