#pragma once

#include "pmq/domain/ports/lock.hpp"
#include "pmq/platform/win32.hpp"

namespace pmq::platform {

// ILock nad CRITICAL_SECTION; DeleteCriticalSection u destruktoru.
class CriticalSectionLock final : public domain::ILock {
public:
    CriticalSectionLock();
    ~CriticalSectionLock() override;

    void lock() override;
    void unlock() override;

private:
    CRITICAL_SECTION section_;
};

} // namespace pmq::platform
