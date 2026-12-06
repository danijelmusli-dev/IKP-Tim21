#pragma once

#include "pmq/application/ack_message.hpp"
#include "pmq/application/get_queue_status.hpp"
#include "pmq/application/receive_message.hpp"
#include "pmq/application/release_consumer.hpp"
#include "pmq/application/requeue_expired.hpp"
#include "pmq/application/send_message.hpp"
#include "pmq/contract/broker_service.hpp"

#include <cstddef>
#include <cstdint>
#include <string>

namespace pmq::application {

// Fasada ugovora A <-> B: svaka metoda delegira jednom use-case-u.
// Thread-safety obezbeđuju ILock-ovi unutar reda i in-flight mape.
class BrokerService final : public contract::IBrokerService {
public:
    // Poruka bez ACK-a duže od ackTimeout (ms) vraća se u READY (requeueExpired).
    static constexpr domain::Millis kDefaultAckTimeout = 30000;

    BrokerService(domain::IMessageQueue& queue, domain::IInFlightStore& inFlight,
                  domain::IClock& clock, domain::IIdGenerator& ids,
                  domain::Millis ackTimeout = kDefaultAckTimeout);

    contract::SendResult send(std::uint8_t rawPriority, std::string payload) override;
    contract::ReceiveResult receive(contract::ConsumerId consumer) override;
    contract::AckResult ack(contract::MessageId id) override;
    contract::QueueStatus status() const override;
    void releaseConsumer(contract::ConsumerId consumer) override;
    // Nije deo ugovora: poziva ga nit ExpiryMonitor (composition root). Vraća broj poruka.
    std::size_t requeueExpired();

private:
    SendMessage sendMessage_;
    ReceiveMessage receiveMessage_;
    AckMessage ackMessage_;
    GetQueueStatus getQueueStatus_;
    RequeueExpired requeueExpired_;
    ReleaseConsumer releaseConsumer_;
};

} // namespace pmq::application
