#include "pmq/application/ack_message.hpp"

namespace pmq::application {

AckMessage::AckMessage(domain::IInFlightStore& inFlight) : inFlight_(inFlight) {}

contract::AckResult AckMessage::execute(contract::MessageId id) {
    if (!inFlight_.take(id)) {
        return contract::Rejected{contract::ErrorCode::UnknownId};
    }
    return std::monostate{};
}

} // namespace pmq::application
