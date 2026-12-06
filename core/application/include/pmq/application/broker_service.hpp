#pragma once

#include "pmq/application/ack_message.hpp"
#include "pmq/application/get_queue_status.hpp"
#include "pmq/application/receive_message.hpp"
#include "pmq/application/send_message.hpp"
#include "pmq/contract/broker_service.hpp"

#include <cstdint>
#include <string>

namespace pmq::application {

// Fasada ugovora A <-> B: svaka metoda delegira jednom use-case-u.
// Thread-safety obezbeđuju ILock-ovi unutar reda i in-flight mape.
class BrokerService final : public contract::IBrokerService {
public:
    BrokerService(domain::IMessageQueue& queue, domain::IInFlightStore& inFlight,
                  domain::IClock& clock, domain::IIdGenerator& ids);

    contract::SendResult send(std::uint8_t rawPriority, std::string payload) override;
    contract::ReceiveResult receive(contract::ConsumerId consumer) override;
    contract::AckResult ack(contract::MessageId id) override;
    contract::QueueStatus status() const override;
    // Vraćanje poruka u READY dolazi sa use-case-om ReleaseConsumer (A7); do tada ne radi ništa.
    void releaseConsumer(contract::ConsumerId consumer) override;

private:
    SendMessage sendMessage_;
    ReceiveMessage receiveMessage_;
    AckMessage ackMessage_;
    GetQueueStatus getQueueStatus_;
};

} // namespace pmq::application
