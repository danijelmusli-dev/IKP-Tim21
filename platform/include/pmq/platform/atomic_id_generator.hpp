#pragma once

#include "pmq/domain/ports/id_generator.hpp"

#include <atomic>

namespace pmq::platform {

// Rastući id-evi od 1 (0 ostaje „bez id-a“ u protokolu); bezbedno za više niti.
class AtomicIdGenerator final : public domain::IIdGenerator {
public:
    AtomicIdGenerator() = default;

    domain::MessageId next() override;

private:
    std::atomic<domain::MessageId> next_{1};
};

} // namespace pmq::platform
