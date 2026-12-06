#include "pmq/application/send_message.hpp"

#include "pmq/domain/message.hpp"
#include "pmq/domain/priority_policy.hpp"

#include <memory>
#include <utility>

namespace pmq::application {

SendMessage::SendMessage(domain::IMessageQueue& queue, domain::IClock& clock,
                         domain::IIdGenerator& ids)
    : queue_(queue), clock_(clock), ids_(ids) {}

contract::SendResult SendMessage::execute(std::uint8_t rawPriority, std::string payload) {
    const auto priority = domain::PriorityPolicy::parse(rawPriority);
    if (!priority) {
        return contract::Rejected{contract::ErrorCode::InvalidPriority};
    }
    if (payload.empty()) {
        return contract::Rejected{contract::ErrorCode::EmptyPayload};
    }
    // Id je rastući, pa služi i kao seq (razbija izjednačenje sentAt).
    const domain::MessageId id = ids_.next();
    queue_.insert(std::make_unique<domain::Message>(
        id, *priority, std::move(payload), static_cast<domain::Sequence>(id), clock_.now()));
    return contract::SendAccepted{id, *priority};
}

} // namespace pmq::application
