#pragma once

#include "pmq/domain/ports/clock.hpp"

namespace pmq::platform {

// Monotoni sat preko GetTickCount64 (milisekunde od starta sistema).
class TickClock final : public domain::IClock {
public:
    TickClock() = default;

    domain::Millis now() const override;
};

} // namespace pmq::platform
