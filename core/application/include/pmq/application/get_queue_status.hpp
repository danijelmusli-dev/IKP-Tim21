#pragma once

#include "pmq/contract/broker_service.hpp"
#include "pmq/domain/ports/in_flight_store.hpp"
#include "pmq/domain/ports/message_queue.hpp"

namespace pmq::application {

// QUEUE_STATUS: READY po prioritetu + broj IN_FLIGHT poruka.
class GetQueueStatus {
public:
    GetQueueStatus(const domain::IMessageQueue& queue, const domain::IInFlightStore& inFlight);

    contract::QueueStatus execute() const;

private:
    const domain::IMessageQueue& queue_;
    const domain::IInFlightStore& inFlight_;
};

} // namespace pmq::application
