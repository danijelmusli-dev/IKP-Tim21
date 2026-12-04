#pragma once

#include "pmq/domain/message.hpp"
#include "pmq/domain/ports/port.hpp"

#include <cstdint>
#include <memory>

namespace pmq::domain {

struct ReadyCounts {
    std::uint32_t high;
    std::uint32_t medium;
    std::uint32_t low;
};

// Red READY poruka, uvek sortiran po OrderingKey. Implementacija: SortedListQueue.
class IMessageQueue : public Port {
public:
    virtual void insert(std::unique_ptr<Message> message) = 0;
    // Poruka sa najvišim prioritetom; nullptr ako je red prazan.
    virtual std::unique_ptr<Message> pop() = 0;
    virtual ReadyCounts counts() const = 0;
};

} // namespace pmq::domain
