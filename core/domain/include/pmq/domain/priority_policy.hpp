#pragma once

#include "pmq/domain/types.hpp"

#include <cstdint>
#include <optional>

namespace pmq::domain {

// Pravilo prioriteta iz teme 2.c: 0..2 su validni, 255 znači "nije zadat" (-> Low),
// sve ostalo je nevalidan prioritet (std::nullopt).
class PriorityPolicy {
public:
    static constexpr std::uint8_t kNotSpecified = 255;

    static std::optional<Priority> parse(std::uint8_t raw);
};

} // namespace pmq::domain
