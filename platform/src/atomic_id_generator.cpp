#include "pmq/platform/atomic_id_generator.hpp"

namespace pmq::platform {

domain::MessageId AtomicIdGenerator::next() {
    return next_.fetch_add(1, std::memory_order_relaxed);
}

} // namespace pmq::platform
