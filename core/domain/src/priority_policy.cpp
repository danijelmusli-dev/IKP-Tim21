#include "pmq/domain/priority_policy.hpp"

namespace pmq::domain {

std::optional<Priority> PriorityPolicy::parse(std::uint8_t raw) {
    switch (raw) {
    case 0:
        return Priority::Low;
    case 1:
        return Priority::Medium;
    case 2:
        return Priority::High;
    case kNotSpecified:
        return Priority::Low;
    default:
        return std::nullopt;
    }
}

} // namespace pmq::domain
