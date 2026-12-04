#pragma once

#include "pmq/domain/types.hpp"

namespace pmq::domain {

// Ključ poretka u redu: prioritet opadajuće, pa sentAt rastuće, pa seq rastuće.
struct OrderingKey {
    Priority priority;
    Millis sentAt;
    Sequence seq;

    // true ako poruka sa ovim ključem izlazi iz reda pre poruke sa ključem other.
    bool precedes(const OrderingKey& other) const;
};

} // namespace pmq::domain
