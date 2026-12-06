#pragma once

#include "pmq/domain/ports/id_generator.hpp"

#include <atomic>

namespace pmq::core_testing {

// Test dvojnik za IIdGenerator: 1, 2, 3, ... (isto ponašanje kao AtomicIdGenerator).
class SequentialIdGenerator final : public domain::IIdGenerator {
public:
    domain::MessageId next() override { return next_++; }

private:
    std::atomic<domain::MessageId> next_{1};
};

} // namespace pmq::core_testing
