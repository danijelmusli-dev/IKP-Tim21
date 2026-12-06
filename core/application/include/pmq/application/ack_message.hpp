#pragma once

#include "pmq/contract/broker_service.hpp"
#include "pmq/domain/ports/in_flight_store.hpp"

namespace pmq::application {

// ACK: poruka se briše tek ovde. take iz in-flight; nepoznat id -> UnknownId.
class AckMessage {
public:
    explicit AckMessage(domain::IInFlightStore& inFlight);

    contract::AckResult execute(contract::MessageId id);

private:
    domain::IInFlightStore& inFlight_;
};

} // namespace pmq::application
