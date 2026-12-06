#include "pmq/application/release_consumer.hpp"

#include "pmq/application/requeue_batch.hpp"

namespace pmq::application {

ReleaseConsumer::ReleaseConsumer(domain::IMessageQueue& queue, domain::IInFlightStore& inFlight)
    : queue_(queue), inFlight_(inFlight) {}

std::size_t ReleaseConsumer::execute(contract::ConsumerId consumer) {
    return requeueBatch(queue_, inFlight_.takeByConsumer(consumer));
}

} // namespace pmq::application
