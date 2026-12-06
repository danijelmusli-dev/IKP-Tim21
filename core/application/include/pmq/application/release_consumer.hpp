#pragma once

#include "pmq/contract/broker_service.hpp"
#include "pmq/domain/ports/in_flight_store.hpp"
#include "pmq/domain/ports/message_queue.hpp"

#include <cstddef>

namespace pmq::application {

// Prekid veze Consumera: sve njegove IN_FLIGHT poruke odmah se vraćaju u red kao READY.
class ReleaseConsumer {
public:
    ReleaseConsumer(domain::IMessageQueue& queue, domain::IInFlightStore& inFlight);

    // Broj vraćenih poruka; 0 za nepoznatog Consumera.
    std::size_t execute(contract::ConsumerId consumer);

private:
    domain::IMessageQueue& queue_;
    domain::IInFlightStore& inFlight_;
};

} // namespace pmq::application
