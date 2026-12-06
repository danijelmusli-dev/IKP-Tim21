#include "pmq/application/get_queue_status.hpp"

namespace pmq::application {

GetQueueStatus::GetQueueStatus(const domain::IMessageQueue& queue,
                               const domain::IInFlightStore& inFlight)
    : queue_(queue), inFlight_(inFlight) {}

// Dva odvojena čitanja pod dva lock-a: zbir nije atomski snimak, ali nijedna nit ne drži oba.
contract::QueueStatus GetQueueStatus::execute() const {
    const domain::ReadyCounts ready = queue_.counts();
    return contract::QueueStatus{ready.high, ready.medium, ready.low, inFlight_.count()};
}

} // namespace pmq::application
