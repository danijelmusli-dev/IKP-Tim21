#include "pmq/core_testing/std_mutex_lock.hpp"
#include "pmq/structures/sorted_list_queue.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <memory>
#include <random>
#include <stdexcept>
#include <thread>
#include <vector>

namespace pmq::structures {
namespace {

using domain::Message;
using domain::MessageId;
using domain::Millis;
using domain::Priority;
using domain::Sequence;

std::unique_ptr<Message> makeMessage(MessageId id, Priority priority, Sequence seq,
                                     Millis sentAt = 0) {
    return std::make_unique<Message>(id, priority, "p", seq, sentAt);
}

class SortedListQueueTest : public ::testing::Test {
protected:
    core_testing::StdMutexLock lock_;
    SortedListQueue queue_{lock_};

    MessageId popId() {
        auto message = queue_.pop();
        return message ? message->id() : 0;
    }
};

TEST_F(SortedListQueueTest, PopOnEmptyReturnsNull) {
    EXPECT_EQ(queue_.pop(), nullptr);
}

TEST_F(SortedListQueueTest, PopsByPriorityHighMediumLow) {
    queue_.insert(makeMessage(1, Priority::Low, 1));
    queue_.insert(makeMessage(2, Priority::High, 2));
    queue_.insert(makeMessage(3, Priority::Medium, 3));
    EXPECT_EQ(popId(), 2U);
    EXPECT_EQ(popId(), 3U);
    EXPECT_EQ(popId(), 1U);
    EXPECT_EQ(queue_.pop(), nullptr);
}

TEST_F(SortedListQueueTest, SamePriorityPopsSmallerSeqFirstEvenIfInsertedLater) {
    queue_.insert(makeMessage(20, Priority::High, 20, 100));
    queue_.insert(makeMessage(10, Priority::High, 10, 100));
    EXPECT_EQ(popId(), 10U);
    EXPECT_EQ(popId(), 20U);
}

TEST_F(SortedListQueueTest, SamePriorityPopsEarlierSentAtFirst) {
    queue_.insert(makeMessage(1, Priority::Medium, 1, 500));
    queue_.insert(makeMessage(2, Priority::Medium, 2, 300));
    EXPECT_EQ(popId(), 2U);
    EXPECT_EQ(popId(), 1U);
}

TEST_F(SortedListQueueTest, InsertsIntoEmptyMiddleGroup) {
    queue_.insert(makeMessage(1, Priority::High, 1));
    queue_.insert(makeMessage(2, Priority::Low, 2));
    queue_.insert(makeMessage(3, Priority::Medium, 3));
    queue_.insert(makeMessage(4, Priority::Medium, 4));
    EXPECT_EQ(popId(), 1U);
    EXPECT_EQ(popId(), 3U);
    EXPECT_EQ(popId(), 4U);
    EXPECT_EQ(popId(), 2U);
}

TEST_F(SortedListQueueTest, RequeuedMessageReturnsToOriginalPlace) {
    queue_.insert(makeMessage(1, Priority::High, 1));
    queue_.insert(makeMessage(2, Priority::High, 2));
    queue_.insert(makeMessage(3, Priority::High, 3));
    auto first = queue_.pop();
    first->markDelivered(7, 10);
    first->markReady();
    queue_.insert(std::move(first));
    EXPECT_EQ(popId(), 1U);
    EXPECT_EQ(popId(), 2U);
    EXPECT_EQ(popId(), 3U);
}

TEST_F(SortedListQueueTest, CountsPerPriority) {
    queue_.insert(makeMessage(1, Priority::High, 1));
    queue_.insert(makeMessage(2, Priority::Low, 2));
    queue_.insert(makeMessage(3, Priority::Low, 3));
    queue_.insert(makeMessage(4, Priority::Medium, 4));
    domain::ReadyCounts counts = queue_.counts();
    EXPECT_EQ(counts.high, 1U);
    EXPECT_EQ(counts.medium, 1U);
    EXPECT_EQ(counts.low, 2U);
    queue_.pop();
    queue_.pop();
    counts = queue_.counts();
    EXPECT_EQ(counts.high, 0U);
    EXPECT_EQ(counts.medium, 0U);
    EXPECT_EQ(counts.low, 2U);
}

TEST_F(SortedListQueueTest, RejectsNullAndInFlightMessages) {
    EXPECT_THROW(queue_.insert(nullptr), std::invalid_argument);
    auto message = makeMessage(1, Priority::High, 1);
    message->markDelivered(7, 10);
    EXPECT_THROW(queue_.insert(std::move(message)), std::logic_error);
    EXPECT_EQ(queue_.pop(), nullptr);
}

TEST_F(SortedListQueueTest, DestroysLongListWithoutRecursion) {
    auto queue = std::make_unique<SortedListQueue>(lock_);
    for (Sequence seq = 1; seq <= 200000; ++seq) {
        queue->insert(makeMessage(static_cast<MessageId>(seq), Priority::Low, seq));
    }
    EXPECT_EQ(queue->counts().low, 200000U);
    queue.reset();
}

// Referentni model: najmanji ključ po precedes; poredi se svaki pop i brojači.
class ReferenceQueue {
public:
    void insert(const Message& message) { keys_.push_back({message.id(), message.orderingKey()}); }
    MessageId pop() {
        if (keys_.empty()) {
            return 0;
        }
        auto best = std::min_element(keys_.begin(), keys_.end(), [](const auto& a, const auto& b) {
            return a.second.precedes(b.second);
        });
        const MessageId id = best->first;
        keys_.erase(best);
        return id;
    }
    std::size_t count(Priority priority) const {
        return static_cast<std::size_t>(
            std::count_if(keys_.begin(), keys_.end(),
                          [&](const auto& k) { return k.second.priority == priority; }));
    }

private:
    std::vector<std::pair<MessageId, domain::OrderingKey>> keys_;
};

TEST_F(SortedListQueueTest, MatchesReferenceModelUnderMixedOperations) {
    std::mt19937 random(42);
    ReferenceQueue reference;
    std::vector<std::unique_ptr<Message>> popped;
    Sequence seq = 0;
    for (int step = 0; step < 20000; ++step) {
        const unsigned op = random() % 10;
        if (op < 5) {
            ++seq;
            auto message = makeMessage(static_cast<MessageId>(seq),
                                       static_cast<Priority>(random() % 3), seq, seq / 4);
            reference.insert(*message);
            queue_.insert(std::move(message));
        } else if (op < 6 && !popped.empty()) {
            const std::size_t index = random() % popped.size();
            auto message = std::move(popped[index]);
            popped.erase(popped.begin() + static_cast<std::ptrdiff_t>(index));
            reference.insert(*message);
            queue_.insert(std::move(message));
        } else {
            const int burst = op == 9 ? 8 : 1;
            for (int i = 0; i < burst; ++i) {
                auto message = queue_.pop();
                ASSERT_EQ(message ? message->id() : 0U, reference.pop()) << "korak " << step;
                if (message) {
                    popped.push_back(std::move(message));
                }
            }
        }
        const domain::ReadyCounts counts = queue_.counts();
        ASSERT_EQ(counts.high, reference.count(Priority::High)) << "korak " << step;
        ASSERT_EQ(counts.medium, reference.count(Priority::Medium)) << "korak " << step;
        ASSERT_EQ(counts.low, reference.count(Priority::Low)) << "korak " << step;
    }
}

TEST_F(SortedListQueueTest, ConcurrentInsertsKeepEveryMessageInOrder) {
    constexpr int kThreads = 4;
    constexpr int kPerThread = 2000;
    std::vector<std::thread> producers;
    for (int t = 0; t < kThreads; ++t) {
        producers.emplace_back([this, t] {
            for (int i = 0; i < kPerThread; ++i) {
                const auto seq = static_cast<Sequence>(t * kPerThread + i + 1);
                queue_.insert(
                    makeMessage(static_cast<MessageId>(seq), static_cast<Priority>(seq % 3), seq));
            }
        });
    }
    for (auto& producer : producers) {
        producer.join();
    }
    int total = 0;
    std::unique_ptr<Message> previous;
    while (auto message = queue_.pop()) {
        if (previous) {
            EXPECT_FALSE(message->orderingKey().precedes(previous->orderingKey()));
        }
        previous = std::move(message);
        ++total;
    }
    EXPECT_EQ(total, kThreads * kPerThread);
}

} // namespace
} // namespace pmq::structures
