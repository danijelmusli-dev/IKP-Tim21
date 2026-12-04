#include "pmq/domain/ordering_key.hpp"

#include <type_traits>

namespace pmq::domain {

namespace {

auto rank(Priority priority) {
    return static_cast<std::underlying_type_t<Priority>>(priority);
}

} // namespace

bool OrderingKey::precedes(const OrderingKey& other) const {
    if (priority != other.priority) {
        return rank(priority) > rank(other.priority);
    }
    if (sentAt != other.sentAt) {
        return sentAt < other.sentAt;
    }
    return seq < other.seq;
}

} // namespace pmq::domain
