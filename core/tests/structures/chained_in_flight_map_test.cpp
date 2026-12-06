#include "pmq/core_testing/std_mutex_lock.hpp"
#include "pmq/structures/chained_in_flight_map.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <iterator>
#include <map>
#include <memory>
#include <random>
#include <stdexcept>
#include <thread>
#include <vector>

namespace pmq::structures {
namespace {

using domain::ConsumerId;
using domain::Message;
using domain::MessageId;
using domain::Millis;
using domain::Priority;

constexpr std::size_t kBuckets = ChainedInFlightMap::kBuckets;

std::unique_ptr<Message> makeInFlight(MessageId id, ConsumerId consumer = 1,
                                      Millis deliveredAt = 0) {
    auto message = std::make_unique<Message>(id, Priority::Medium, "p", id, 0);
    message->markDelivered(consumer, deliveredAt);
    return message;
}

std::vector<MessageId> sortedIds(const domain::MessageBatch& batch) {
    std::vector<MessageId> ids;
    for (const auto& message : batch) {
        ids.push_back(message->id());
    }
    std::sort(ids.begin(), ids.end());
    return ids;
}

class ChainedInFlightMapTest : public ::testing::Test {
protected:
    core_testing::StdMutexLock lock_;
    ChainedInFlightMap map_{lock_};
};

TEST_F(ChainedInFlightMapTest, StartsEmpty) {
    EXPECT_EQ(map_.count(), 0U);
    EXPECT_EQ(map_.take(1), nullptr);
}

TEST_F(ChainedInFlightMapTest, PutThenTakeReturnsSameMessage) {
    map_.put(makeInFlight(7, 3, 100));
    EXPECT_EQ(map_.count(), 1U);
    auto message = map_.take(7);
    ASSERT_NE(message, nullptr);
    EXPECT_EQ(message->id(), 7U);
    EXPECT_EQ(message->consumer(), 3U);
    EXPECT_EQ(message->deliveredAt(), 100U);
    EXPECT_EQ(map_.count(), 0U);
}

TEST_F(ChainedInFlightMapTest, TakeOfMissingIdReturnsNull) {
    map_.put(makeInFlight(1));
    EXPECT_EQ(map_.take(2), nullptr);
    EXPECT_EQ(map_.count(), 1U);
}

TEST_F(ChainedInFlightMapTest, TakeRemovesMessageSoSecondTakeIsEmpty) {
    map_.put(makeInFlight(5));
    EXPECT_NE(map_.take(5), nullptr);
    EXPECT_EQ(map_.take(5), nullptr);
}

TEST_F(ChainedInFlightMapTest, CollidingIdsShareBucketAndStayIndependent) {
    const MessageId first = 5;
    const MessageId second = first + kBuckets;
    const MessageId third = first + 2 * kBuckets;
    map_.put(makeInFlight(first));
    map_.put(makeInFlight(second));
    map_.put(makeInFlight(third));
    EXPECT_EQ(map_.count(), 3U);

    auto middle = map_.take(second);
    ASSERT_NE(middle, nullptr);
    EXPECT_EQ(middle->id(), second);
    EXPECT_EQ(map_.take(second), nullptr);
    EXPECT_NE(map_.take(third), nullptr);
    EXPECT_NE(map_.take(first), nullptr);
    EXPECT_EQ(map_.count(), 0U);
}

TEST_F(ChainedInFlightMapTest, TakeFromHeadMiddleAndTailOfChain) {
    // Isti bucket: lanac je third -> second -> first (novi ulazi na glavu).
    const MessageId ids[] = {3, 3 + kBuckets, 3 + 2 * kBuckets, 3 + 3 * kBuckets};
    for (const MessageId id : ids) {
        map_.put(makeInFlight(id));
    }
    for (const MessageId id : {ids[3], ids[0], ids[2], ids[1]}) {
        auto message = map_.take(id);
        ASSERT_NE(message, nullptr) << "id " << id;
        EXPECT_EQ(message->id(), id);
    }
    EXPECT_EQ(map_.count(), 0U);
}

TEST_F(ChainedInFlightMapTest, IdZeroAndMultiplesOfBucketCountWork) {
    map_.put(makeInFlight(0));
    map_.put(makeInFlight(kBuckets));
    EXPECT_NE(map_.take(kBuckets), nullptr);
    EXPECT_NE(map_.take(0), nullptr);
}

TEST_F(ChainedInFlightMapTest, TakeExpiredReturnsOnlyExpiredMessages) {
    map_.put(makeInFlight(1, 1, 1000));
    map_.put(makeInFlight(2, 1, 5000));
    map_.put(makeInFlight(3, 2, 3000));
    const auto expired = map_.takeExpired(/*now=*/32000, /*timeout=*/30000);
    EXPECT_EQ(sortedIds(expired), (std::vector<MessageId>{1}));
    EXPECT_EQ(map_.count(), 2U);
    EXPECT_NE(map_.take(2), nullptr);
    EXPECT_NE(map_.take(3), nullptr);
}

TEST_F(ChainedInFlightMapTest, TakeExpiredIncludesExactlyTimeoutAndExcludesJustBefore) {
    map_.put(makeInFlight(1, 1, 1000));
    map_.put(makeInFlight(2, 1, 1001));
    const auto expired = map_.takeExpired(/*now=*/31000, /*timeout=*/30000);
    EXPECT_EQ(sortedIds(expired), (std::vector<MessageId>{1}));
    EXPECT_EQ(map_.count(), 1U);
}

TEST_F(ChainedInFlightMapTest, TakeExpiredOnNothingExpiredReturnsEmpty) {
    map_.put(makeInFlight(1, 1, 1000));
    EXPECT_TRUE(map_.takeExpired(2000, 30000).empty());
    EXPECT_EQ(map_.count(), 1U);
}

TEST_F(ChainedInFlightMapTest, TakeExpiredFindsMessagesInCollidingBucket) {
    map_.put(makeInFlight(4, 1, 0));
    map_.put(makeInFlight(4 + kBuckets, 1, 9000));
    map_.put(makeInFlight(4 + 2 * kBuckets, 1, 0));
    const auto expired = map_.takeExpired(10000, 10000);
    EXPECT_EQ(sortedIds(expired), (std::vector<MessageId>{4, 4 + 2 * kBuckets}));
    EXPECT_EQ(map_.count(), 1U);
    EXPECT_NE(map_.take(4 + kBuckets), nullptr);
}

TEST_F(ChainedInFlightMapTest, TakeByConsumerReturnsOnlyThatConsumersMessages) {
    map_.put(makeInFlight(1, 10));
    map_.put(makeInFlight(2, 20));
    map_.put(makeInFlight(3, 10));
    map_.put(makeInFlight(3 + kBuckets, 10));
    const auto released = map_.takeByConsumer(10);
    EXPECT_EQ(sortedIds(released), (std::vector<MessageId>{1, 3, 3 + kBuckets}));
    EXPECT_EQ(map_.count(), 1U);
    EXPECT_NE(map_.take(2), nullptr);
}

TEST_F(ChainedInFlightMapTest, TakeByUnknownConsumerReturnsEmpty) {
    map_.put(makeInFlight(1, 10));
    EXPECT_TRUE(map_.takeByConsumer(99).empty());
    EXPECT_EQ(map_.count(), 1U);
}

TEST_F(ChainedInFlightMapTest, TakenMessagesStayInFlightForCaller) {
    map_.put(makeInFlight(1, 10, 0));
    auto batch = map_.takeByConsumer(10);
    ASSERT_EQ(batch.size(), 1U);
    EXPECT_EQ(batch[0]->state(), domain::MessageState::InFlight);
    EXPECT_NO_THROW(batch[0]->markReady());
}

TEST_F(ChainedInFlightMapTest, RejectsNullReadyAndDuplicateMessages) {
    EXPECT_THROW(map_.put(nullptr), std::invalid_argument);
    auto ready = std::make_unique<Message>(1, Priority::Low, "p", 1, 0);
    EXPECT_THROW(map_.put(std::move(ready)), std::logic_error);

    map_.put(makeInFlight(2));
    EXPECT_THROW(map_.put(makeInFlight(2)), std::logic_error);
    EXPECT_EQ(map_.count(), 1U);
}

TEST_F(ChainedInFlightMapTest, DestroysLongChainWithoutRecursion) {
    // Svi id-evi u istom bucketu; put proverava duplikat, pa je upis O(duzina lanca).
    constexpr MessageId kChainLength = 30000;
    for (MessageId i = 0; i < kChainLength; ++i) {
        map_.put(makeInFlight(i * kBuckets));
    }
    EXPECT_EQ(map_.count(), kChainLength);
}

TEST_F(ChainedInFlightMapTest, MatchesReferenceModelUnderMixedOperations) {
    std::mt19937 random(7);
    std::map<MessageId, ConsumerId> reference;
    MessageId nextId = 1;
    for (int step = 0; step < 20000; ++step) {
        const unsigned op = random() % 10;
        if (op < 5) {
            const ConsumerId consumer = random() % 4;
            // Ids skacu da se često pogode isti bucketi.
            const MessageId id = nextId++ * (op % 2 == 0 ? 1 : static_cast<MessageId>(kBuckets));
            if (reference.count(id) == 0) {
                reference[id] = consumer;
                map_.put(makeInFlight(id, consumer));
            }
        } else if (op < 8) {
            MessageId id = random() % (nextId + 1);
            if (op == 5 && !reference.empty()) {
                id = std::next(reference.begin(), random() % reference.size())->first;
            }
            const bool present = reference.erase(id) > 0;
            ASSERT_EQ(map_.take(id) != nullptr, present) << "korak " << step;
        } else if (op == 8) {
            const ConsumerId consumer = random() % 4;
            std::vector<MessageId> expected;
            for (auto it = reference.begin(); it != reference.end();) {
                if (it->second == consumer) {
                    expected.push_back(it->first);
                    it = reference.erase(it);
                } else {
                    ++it;
                }
            }
            ASSERT_EQ(sortedIds(map_.takeByConsumer(consumer)), expected) << "korak " << step;
        }
        ASSERT_EQ(map_.count(), reference.size()) << "korak " << step;
    }
}

TEST_F(ChainedInFlightMapTest, ConcurrentPutAndTakeLoseNothing) {
    constexpr int kThreads = 4;
    constexpr int kPerThread = 2000;
    std::vector<std::thread> workers;
    for (int t = 0; t < kThreads; ++t) {
        workers.emplace_back([this, t] {
            for (int i = 0; i < kPerThread; ++i) {
                const auto id = static_cast<MessageId>(t * kPerThread + i + 1);
                map_.put(makeInFlight(id));
                if (i % 2 == 0) {
                    EXPECT_NE(map_.take(id), nullptr);
                }
            }
        });
    }
    for (auto& worker : workers) {
        worker.join();
    }
    EXPECT_EQ(map_.count(), static_cast<std::uint32_t>(kThreads * kPerThread / 2));
    EXPECT_EQ(map_.takeByConsumer(1).size(), static_cast<std::size_t>(kThreads * kPerThread / 2));
}

} // namespace
} // namespace pmq::structures
