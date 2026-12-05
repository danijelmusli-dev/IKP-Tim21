#pragma once

#include "pmq/domain/ports/port.hpp"

namespace pmq::domain {

// Međusobno isključivanje. Produkcija: CriticalSectionLock; testovi: StdMutexLock.
class ILock : public Port {
public:
    virtual void lock() = 0;
    virtual void unlock() = 0;
};

} // namespace pmq::domain
