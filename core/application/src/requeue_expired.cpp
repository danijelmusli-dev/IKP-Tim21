#include "pmq/application/requeue_expired.hpp"

#include "pmq/application/requeue_batch.hpp"

namespace pmq::application {

RequeueExpired::RequeueExpired(domain::IMessageQueue& queue, domain::IInFlightStore& inFlight,
                               domain::IClock& clock, domain::Millis timeout)
    : queue_(queue), inFlight_(inFlight), clock_(clock), timeout_(timeout) {}

std::size_t RequeueExpired::execute() {
    return requeueBatch(queue_, inFlight_.takeExpired(clock_.now(), timeout_));
}

} // namespace pmq::application
