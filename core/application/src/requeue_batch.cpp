#include "pmq/application/requeue_batch.hpp"

#include <utility>

namespace pmq::application {

std::size_t requeueBatch(domain::IMessageQueue& queue, domain::MessageBatch batch) {
    const std::size_t count = batch.size();
    for (auto& message : batch) {
        message->markReady();
        queue.insert(std::move(message));
    }
    return count;
}

} // namespace pmq::application
