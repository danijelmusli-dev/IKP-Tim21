#pragma once

#include "pmq/domain/ports/clock.hpp"
#include "pmq/domain/ports/in_flight_store.hpp"
#include "pmq/domain/ports/message_queue.hpp"

#include <cstddef>

namespace pmq::application {

// Timeout bez ACK-a: poruke IN_FLIGHT duže od timeout-a vraćaju se u red kao READY.
// takeExpired (in-flight otključan) pa insert (red); nikad oba lock-a odjednom.
class RequeueExpired {
public:
    RequeueExpired(domain::IMessageQueue& queue, domain::IInFlightStore& inFlight,
                   domain::IClock& clock, domain::Millis timeout);

    // Broj vraćenih poruka.
    std::size_t execute();

private:
    domain::IMessageQueue& queue_;
    domain::IInFlightStore& inFlight_;
    domain::IClock& clock_;
    domain::Millis timeout_;
};

} // namespace pmq::application
