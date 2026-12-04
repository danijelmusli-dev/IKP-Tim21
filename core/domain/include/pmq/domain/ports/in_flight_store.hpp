#pragma once

#include "pmq/domain/message.hpp"
#include "pmq/domain/ports/port.hpp"

#include <cstdint>
#include <memory>
#include <vector>

namespace pmq::domain {

using MessageBatch = std::vector<std::unique_ptr<Message>>;

// IN_FLIGHT poruke koje čekaju ACK. Implementacija: ChainedInFlightMap.
// Sve take* metode uklanjaju poruke iz skladišta (vlasništvo prelazi na pozivaoca).
class IInFlightStore : public Port {
public:
    virtual void put(std::unique_ptr<Message> message) = 0;
    // nullptr ako poruka sa tim id-em nije IN_FLIGHT.
    virtual std::unique_ptr<Message> take(MessageId id) = 0;
    virtual MessageBatch takeExpired(Millis now, Millis timeout) = 0;
    virtual MessageBatch takeByConsumer(ConsumerId consumer) = 0;
    virtual std::uint32_t count() const = 0;
};

} // namespace pmq::domain
