#include "pmq/platform/critical_section_lock.hpp"

namespace pmq::platform {

CriticalSectionLock::CriticalSectionLock() : section_{} {
    ::InitializeCriticalSection(&section_);
}

CriticalSectionLock::~CriticalSectionLock() {
    ::DeleteCriticalSection(&section_);
}

void CriticalSectionLock::lock() {
    ::EnterCriticalSection(&section_);
}

void CriticalSectionLock::unlock() {
    ::LeaveCriticalSection(&section_);
}

} // namespace pmq::platform
