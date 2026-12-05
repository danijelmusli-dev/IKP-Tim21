#pragma once

#include "pmq/domain/ports/lock.hpp"

#include <mutex>

namespace pmq::core_testing {

// Test dvojnik za ILock na std::mutex; omogućava testove jezgra na Linuxu.
class StdMutexLock final : public domain::ILock {
public:
    void lock() override { mutex_.lock(); }
    void unlock() override { mutex_.unlock(); }

private:
    std::mutex mutex_;
};

} // namespace pmq::core_testing
