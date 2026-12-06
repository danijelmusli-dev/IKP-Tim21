#pragma once

#include "pmq/contract/broker_service.hpp"
#include "pmq/domain/ports/clock.hpp"
#include "pmq/domain/ports/in_flight_store.hpp"
#include "pmq/domain/ports/message_queue.hpp"

namespace pmq::application {

// RECEIVE: pop iz reda, pa put u in-flight sa Consumer-om i deliveredAt.
// Nikad ne drži oba lock-a: pop se završi (red otključan) pre put-a.
class ReceiveMessage {
public:
    ReceiveMessage(domain::IMessageQueue& queue, domain::IInFlightStore& inFlight,
                   domain::IClock& clock);

    // QueueEmpty ako je red prazan. Poruka ostaje u in-flight do ACK-a.
    contract::ReceiveResult execute(contract::ConsumerId consumer);

private:
    domain::IMessageQueue& queue_;
    domain::IInFlightStore& inFlight_;
    domain::IClock& clock_;
};

} // namespace pmq::application
