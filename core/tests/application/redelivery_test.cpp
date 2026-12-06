#include "pmq/application/broker_service.hpp"
#include "pmq/application/release_consumer.hpp"
#include "pmq/application/requeue_expired.hpp"
#include "pmq/core_testing/fake_clock.hpp"
#include "pmq/core_testing/sequential_id_generator.hpp"
#include "pmq/core_testing/std_mutex_lock.hpp"
#include "pmq/structures/chained_in_flight_map.hpp"
#include "pmq/structures/sorted_list_queue.hpp"

#include <gtest/gtest.h>

#include <algorithm>
#include <set>
#include <thread>
#include <variant>
#include <vector>

namespace pmq::application {
namespace {

using contract::Delivery;
using contract::ErrorCode;
using contract::Rejected;
using core_testing::StdMutexLock;

constexpr domain::Millis kTimeout = 30000;

// Red + in-flight mapa + BrokerService sa lažnim satom i dva odvojena lock-a.
struct Rig {
    explicit Rig(domain::Millis timeout = application::BrokerService::kDefaultAckTimeout)
        : broker(queue, inFlight, clock, ids, timeout) {}

    StdMutexLock queueLock;
    StdMutexLock inFlightLock;
    structures::SortedListQueue queue{queueLock};
    structures::ChainedInFlightMap inFlight{inFlightLock};
    core_testing::FakeClock clock{1000};
    core_testing::SequentialIdGenerator ids;
    BrokerService broker;
};

// Sa lažnim satom: timeout od 30 s se "preskače" bez čekanja.
class RedeliveryTest : public ::testing::Test {
protected:
    Rig rig_;
    contract::IBrokerService& service() { return rig_.broker; }

    contract::MessageId sendOk(std::uint8_t priority) {
        return std::get<contract::SendAccepted>(service().send(priority, "x")).id;
    }
    Delivery receiveOk(contract::ConsumerId consumer = 1) {
        return std::get<Delivery>(service().receive(consumer));
    }
};

TEST_F(RedeliveryTest, MessageBeforeTimeoutStaysInFlight) {
    sendOk(1);
    receiveOk();
    rig_.clock.advance(kTimeout - 1);
    EXPECT_EQ(rig_.broker.requeueExpired(), 0U);
    EXPECT_EQ(service().status().inFlight, 1U);
    EXPECT_EQ(service().status().medium, 0U);
}

TEST_F(RedeliveryTest, MessageAtTimeoutReturnsToReady) {
    const auto id = sendOk(1);
    receiveOk();
    rig_.clock.advance(kTimeout);
    EXPECT_EQ(rig_.broker.requeueExpired(), 1U);
    EXPECT_EQ(service().status().inFlight, 0U);
    EXPECT_EQ(service().status().medium, 1U);
    EXPECT_EQ(receiveOk(2).id, id);
}

TEST_F(RedeliveryTest, RequeuedMessageKeepsItsPlaceInQueue) {
    const auto older = sendOk(2);
    rig_.clock.advance(10);
    const auto newer = sendOk(2);
    EXPECT_EQ(receiveOk().id, older);

    rig_.clock.advance(kTimeout);
    rig_.broker.requeueExpired();

    // Stariji id izlazi pre mlađeg iako je mlađi već čekao u redu (isti seq i sentAt).
    EXPECT_EQ(receiveOk(2).id, older);
    EXPECT_EQ(receiveOk(2).id, newer);
}

TEST_F(RedeliveryTest, RequeuedHighStillBeatsWaitingLow) {
    const auto high = sendOk(2);
    receiveOk();
    sendOk(0);
    rig_.clock.advance(kTimeout);
    rig_.broker.requeueExpired();
    EXPECT_EQ(receiveOk(2).id, high);
}

TEST_F(RedeliveryTest, LateAckGetsUnknownIdAndMessageStaysReady) {
    const auto id = sendOk(1);
    receiveOk();
    rig_.clock.advance(kTimeout);
    rig_.broker.requeueExpired();

    const auto result = service().ack(id);
    ASSERT_TRUE(std::holds_alternative<Rejected>(result));
    EXPECT_EQ(std::get<Rejected>(result).reason, ErrorCode::UnknownId);
    EXPECT_EQ(service().status().medium, 1U);
    EXPECT_EQ(service().status().inFlight, 0U);
}

TEST_F(RedeliveryTest, AckBeforeTimeoutWinsAndNothingIsRequeued) {
    const auto id = sendOk(1);
    receiveOk();
    EXPECT_TRUE(std::holds_alternative<std::monostate>(service().ack(id)));
    rig_.clock.advance(kTimeout);
    EXPECT_EQ(rig_.broker.requeueExpired(), 0U);
    EXPECT_EQ(service().status().medium, 0U);
}

TEST_F(RedeliveryTest, RedeliveredMessageCanTimeOutAgainAndBeAckedByNewConsumer) {
    const auto id = sendOk(1);
    receiveOk(1);
    rig_.clock.advance(kTimeout);
    rig_.broker.requeueExpired();
    receiveOk(2);
    rig_.clock.advance(kTimeout - 1); // rok se računa od nove isporuke, ne od prve
    EXPECT_EQ(rig_.broker.requeueExpired(), 0U);
    rig_.clock.advance(1);
    EXPECT_EQ(rig_.broker.requeueExpired(), 1U);
    receiveOk(3);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(service().ack(id)));
}

TEST_F(RedeliveryTest, OnlyExpiredMessagesAreRequeued) {
    const auto early = sendOk(1);
    receiveOk();
    rig_.clock.advance(20000);
    sendOk(1);
    receiveOk();
    rig_.clock.advance(10000); // prva 30 s u in-flight, druga 10 s

    EXPECT_EQ(rig_.broker.requeueExpired(), 1U);
    EXPECT_EQ(service().status().inFlight, 1U);
    EXPECT_EQ(receiveOk(2).id, early);
}

TEST_F(RedeliveryTest, CustomTimeoutIsHonored) {
    Rig shortTimeout(500);
    shortTimeout.broker.send(1, "x");
    shortTimeout.broker.receive(1);
    shortTimeout.clock.advance(499);
    EXPECT_EQ(shortTimeout.broker.requeueExpired(), 0U);
    shortTimeout.clock.advance(1);
    EXPECT_EQ(shortTimeout.broker.requeueExpired(), 1U);
}

TEST_F(RedeliveryTest, ReleaseConsumerReturnsOnlyThatConsumersMessages) {
    const auto a = sendOk(2);
    const auto b = sendOk(1);
    const auto c = sendOk(0);
    receiveOk(1); // a
    receiveOk(2); // b
    receiveOk(1); // c
    ASSERT_EQ(service().status().inFlight, 3U);

    service().releaseConsumer(1);

    const contract::QueueStatus status = service().status();
    EXPECT_EQ(status.inFlight, 1U);
    EXPECT_EQ(status.high, 1U);
    EXPECT_EQ(status.low, 1U);
    EXPECT_EQ(status.medium, 0U);
    EXPECT_EQ(receiveOk(3).id, a);
    EXPECT_EQ(receiveOk(3).id, c);
    EXPECT_TRUE(std::holds_alternative<std::monostate>(service().ack(b)));
}

TEST_F(RedeliveryTest, AckOfReleasedMessageIsRejected) {
    const auto id = sendOk(1);
    receiveOk(5);
    service().releaseConsumer(5);
    EXPECT_TRUE(std::holds_alternative<Rejected>(service().ack(id)));
    EXPECT_EQ(service().status().medium, 1U);
}

TEST_F(RedeliveryTest, ReleaseOfUnknownConsumerChangesNothing) {
    sendOk(1);
    receiveOk(1);
    service().releaseConsumer(99);
    EXPECT_EQ(service().status().inFlight, 1U);
}

TEST_F(RedeliveryTest, UseCasesReportHowManyMessagesTheyReturned) {
    for (int i = 0; i < 3; ++i) {
        sendOk(1);
        receiveOk(7);
    }
    ReleaseConsumer release(rig_.queue, rig_.inFlight);
    EXPECT_EQ(release.execute(7), 3U);
    EXPECT_EQ(release.execute(7), 0U);

    receiveOk(1);
    rig_.clock.advance(kTimeout);
    RequeueExpired expire(rig_.queue, rig_.inFlight, rig_.clock, kTimeout);
    EXPECT_EQ(expire.execute(), 1U);
    EXPECT_EQ(expire.execute(), 0U);
}

// Trka ACK / timeout: za svaku poruku pobedi tačno jedan. Ili je ACK uspeo (poruka obrisana)
// ili je timeout vratio poruku u READY (ACK = UnknownId). Nikad oba, nikad nijedan.
TEST_F(RedeliveryTest, AckAndTimeoutRaceNeverLosesOrDuplicatesAMessage) {
    constexpr int kMessages = 2000;
    std::vector<contract::MessageId> ids;
    for (int i = 0; i < kMessages; ++i) {
        ids.push_back(sendOk(static_cast<std::uint8_t>(i % 3)));
        receiveOk(1);
    }
    rig_.clock.advance(kTimeout); // sve su već istekle

    std::set<contract::MessageId> acked;
    std::thread acker([&] {
        for (const auto id : ids) {
            if (std::holds_alternative<std::monostate>(service().ack(id))) {
                acked.insert(id);
            }
        }
    });
    std::thread expirer([&] {
        for (int round = 0; round < 50; ++round) {
            rig_.broker.requeueExpired();
        }
    });
    acker.join();
    expirer.join();

    std::set<contract::MessageId> requeued;
    for (auto result = service().receive(2); std::holds_alternative<Delivery>(result);
         result = service().receive(2)) {
        const auto id = std::get<Delivery>(result).id;
        EXPECT_TRUE(requeued.insert(id).second) << "duplikat " << id;
    }
    EXPECT_EQ(acked.size() + requeued.size(), static_cast<std::size_t>(kMessages));
    for (const auto id : requeued) {
        EXPECT_EQ(acked.count(id), 0U) << "id " << id << " je i potvrđen i vraćen";
    }
}

} // namespace
} // namespace pmq::application
