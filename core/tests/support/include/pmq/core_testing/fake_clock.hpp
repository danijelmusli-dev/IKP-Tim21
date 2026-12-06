#pragma once

#include "pmq/domain/ports/clock.hpp"

#include <atomic>

namespace pmq::core_testing {

// Lažni sat: vreme se pomera ručno, pa testovi timeout-a ne čekaju 30 s.
class FakeClock final : public domain::IClock {
public:
    explicit FakeClock(domain::Millis start = 0) : now_(start) {}

    domain::Millis now() const override { return now_; }
    void set(domain::Millis value) { now_ = value; }
    void advance(domain::Millis delta) { now_ += delta; }

private:
    std::atomic<domain::Millis> now_;
};

} // namespace pmq::core_testing
