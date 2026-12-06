#include "pmq/application/broker_service.hpp"

#include <utility>

namespace pmq::application {

BrokerService::BrokerService(domain::IMessageQueue& queue, domain::IInFlightStore& inFlight,
                             domain::IClock& clock, domain::IIdGenerator& ids,
                             domain::Millis ackTimeout)
    : sendMessage_(queue, clock, ids), receiveMessage_(queue, inFlight, clock),
      ackMessage_(inFlight), getQueueStatus_(queue, inFlight),
      requeueExpired_(queue, inFlight, clock, ackTimeout), releaseConsumer_(queue, inFlight) {}

contract::SendResult BrokerService::send(std::uint8_t rawPriority, std::string payload) {
    return sendMessage_.execute(rawPriority, std::move(payload));
}

contract::ReceiveResult BrokerService::receive(contract::ConsumerId consumer) {
    return receiveMessage_.execute(consumer);
}

contract::AckResult BrokerService::ack(contract::MessageId id) {
    return ackMessage_.execute(id);
}

contract::QueueStatus BrokerService::status() const {
    return getQueueStatus_.execute();
}

void BrokerService::releaseConsumer(contract::ConsumerId consumer) {
    releaseConsumer_.execute(consumer);
}

std::size_t BrokerService::requeueExpired() {
    return requeueExpired_.execute();
}

} // namespace pmq::application
