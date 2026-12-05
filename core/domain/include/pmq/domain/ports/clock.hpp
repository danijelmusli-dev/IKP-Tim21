#pragma once

#include "pmq/domain/ports/port.hpp"
#include "pmq/domain/types.hpp"

namespace pmq::domain {

// Monotoni sat u milisekundama. Produkcija: TickClock; testovi: lažni sat.
class IClock : public Port {
public:
    virtual Millis now() const = 0;
};

} // namespace pmq::domain
