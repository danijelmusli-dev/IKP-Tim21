#pragma once

#include "pmq/domain/ports/port.hpp"
#include "pmq/domain/types.hpp"

namespace pmq::domain {

// Jedinstveni, rastući identifikatori poruka; bezbedno za više niti.
class IIdGenerator : public Port {
public:
    virtual MessageId next() = 0;
};

} // namespace pmq::domain
