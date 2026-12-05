#include "pmq/domain/message.hpp"

#include <gtest/gtest.h>

#include <stdexcept>

namespace pmq::domain {
namespace {

Message makeMessage() {
    return Message{42, Priority::High, "zdravo", 7, 1000};
}

TEST(Message, NewMessageIsReadyWithGivenData) {
    const Message message = makeMessage();

    EXPECT_EQ(message.id(), 42U);
    EXPECT_EQ(message.priority(), Priority::High);
    EXPECT_EQ(message.payload(), "zdravo");
    EXPECT_EQ(message.seq(), 7U);
    EXPECT_EQ(message.sentAt(), 1000U);
    EXPECT_EQ(message.state(), MessageState::Ready);
}

TEST(Message, OrderingKeyComesFromPrioritySentAtAndSeq) {
    const OrderingKey key = makeMessage().orderingKey();

    EXPECT_EQ(key.priority, Priority::High);
    EXPECT_EQ(key.sentAt, 1000U);
    EXPECT_EQ(key.seq, 7U);
}

TEST(Message, MarkDeliveredMovesToInFlightAndRecordsConsumer) {
    Message message = makeMessage();

    message.markDelivered(3, 5000);

    EXPECT_EQ(message.state(), MessageState::InFlight);
    EXPECT_EQ(message.consumer(), 3U);
    EXPECT_EQ(message.deliveredAt(), 5000U);
}

TEST(Message, MarkReadyKeepsOriginalSeqAndSentAt) {
    Message message = makeMessage();
    message.markDelivered(3, 5000);

    message.markReady();

    EXPECT_EQ(message.state(), MessageState::Ready);
    EXPECT_EQ(message.seq(), 7U);
    EXPECT_EQ(message.sentAt(), 1000U);
}

TEST(Message, InvalidTransitionsThrow) {
    Message message = makeMessage();
    EXPECT_THROW(message.markReady(), std::logic_error);

    message.markDelivered(3, 5000);
    EXPECT_THROW(message.markDelivered(4, 6000), std::logic_error);
}

TEST(Message, ExpiresOnlyWhenInFlightAtLeastTimeout) {
    Message message = makeMessage();
    EXPECT_FALSE(message.isExpired(100000, 30000));

    message.markDelivered(3, 5000);
    EXPECT_FALSE(message.isExpired(34999, 30000));
    EXPECT_TRUE(message.isExpired(35000, 30000));
}

TEST(Message, ClockBeforeDeliveryIsNotExpired) {
    Message message = makeMessage();
    message.markDelivered(3, 5000);

    EXPECT_FALSE(message.isExpired(4000, 0));
}

} // namespace
} // namespace pmq::domain
