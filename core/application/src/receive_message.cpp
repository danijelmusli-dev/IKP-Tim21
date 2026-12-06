#include "pmq/application/receive_message.hpp"

#include <utility>

namespace pmq::application {

ReceiveMessage::ReceiveMessage(domain::IMessageQueue& queue, domain::IInFlightStore& inFlight,
                               domain::IClock& clock)
    : queue_(queue), inFlight_(inFlight), clock_(clock) {}

contract::ReceiveResult ReceiveMessage::execute(contract::ConsumerId consumer) {
    std::unique_ptr<domain::Message> message = queue_.pop();
    if (!message) {
        return contract::QueueEmpty{};
    }
    message->markDelivered(consumer, clock_.now());
    // Kopija pre put-a: posle put-a poruku može odmah uzeti ACK ili timeout druge niti.
    contract::Delivery delivery{message->id(), message->priority(), message->payload()};
    inFlight_.put(std::move(message));
    return delivery;
}

} // namespace pmq::application
