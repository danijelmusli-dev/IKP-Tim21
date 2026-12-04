#include "pmq/domain/ports/clock.hpp"
#include "pmq/domain/ports/id_generator.hpp"
#include "pmq/domain/ports/in_flight_store.hpp"
#include "pmq/domain/ports/lock.hpp"
#include "pmq/domain/ports/message_queue.hpp"

#include <gtest/gtest.h>

#include <type_traits>

namespace pmq::domain {
namespace {

template <typename Port> constexpr bool isPort() {
    return std::is_abstract_v<Port> && std::has_virtual_destructor_v<Port> &&
           !std::is_copy_constructible_v<Port>;
}

TEST(Ports, AreAbstractNonCopyableInterfaces) {
    static_assert(isPort<IMessageQueue>());
    static_assert(isPort<IInFlightStore>());
    static_assert(isPort<IClock>());
    static_assert(isPort<IIdGenerator>());
    static_assert(isPort<ILock>());
    SUCCEED();
}

} // namespace
} // namespace pmq::domain
