#pragma once

#include "pmq/contract/broker_service.hpp"

#include <cstdint>

namespace pmq::domain {

using Priority = contract::Priority;
using MessageId = contract::MessageId;
using ConsumerId = contract::ConsumerId;

// Vreme u milisekundama (izvor: IClock, na Windows-u GetTickCount64).
using Millis = std::uint64_t;

// Redni broj slanja; razbija izjednačenje kada su prioritet i sentAt isti.
using Sequence = std::uint64_t;

} // namespace pmq::domain
