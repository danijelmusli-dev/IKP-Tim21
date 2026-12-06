#pragma once

#include "pmq/contract/broker_service.hpp"
#include "pmq/domain/ports/clock.hpp"
#include "pmq/domain/ports/id_generator.hpp"
#include "pmq/domain/ports/message_queue.hpp"

#include <cstdint>
#include <string>

namespace pmq::application {

// SEND: validira prioritet (PriorityPolicy) i payload, dodeljuje id, seq i sentAt
// i ubacuje poruku u red kao READY.
class SendMessage {
public:
    SendMessage(domain::IMessageQueue& queue, domain::IClock& clock, domain::IIdGenerator& ids);

    // rawPriority: 0..2 validan, 255 = nije zadat (Low), ostalo = InvalidPriority.
    // Prioritet se proverava pre payload-a.
    contract::SendResult execute(std::uint8_t rawPriority, std::string payload);

private:
    domain::IMessageQueue& queue_;
    domain::IClock& clock_;
    domain::IIdGenerator& ids_;
};

} // namespace pmq::application
