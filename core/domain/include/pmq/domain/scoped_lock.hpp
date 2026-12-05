#pragma once

#include "pmq/domain/ports/lock.hpp"

namespace pmq::domain {

// RAII čuvar nad ILock: zaključava u konstruktoru, otključava u destruktoru.
class ScopedLock {
public:
    explicit ScopedLock(ILock& lock) : lock_(lock) { lock_.lock(); }
    ~ScopedLock() { lock_.unlock(); }

    ScopedLock(const ScopedLock&) = delete;
    ScopedLock& operator=(const ScopedLock&) = delete;
    ScopedLock(ScopedLock&&) = delete;
    ScopedLock& operator=(ScopedLock&&) = delete;

private:
    ILock& lock_;
};

} // namespace pmq::domain
