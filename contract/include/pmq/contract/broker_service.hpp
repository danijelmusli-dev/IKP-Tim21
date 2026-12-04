// PRIVREMENO: doslovna kopija ugovora iz CLAUDE.md §6 dok PR-00b ne stigne u main.
// Ovaj commit se izbacuje rebase-om na PR-00b; ne menjati ovde.
#pragma once

#include <cstdint>
#include <string>
#include <variant>

namespace pmq::contract {

enum class Priority : uint8_t { Low = 0, Medium = 1, High = 2 };
using MessageId = uint32_t;
using ConsumerId = uint32_t; // dodeljuje B: jedan po TCP sesiji

enum class ErrorCode { InvalidPriority, EmptyPayload, UnknownId };

struct SendAccepted {
    MessageId id;
    Priority priority;
};
struct Rejected {
    ErrorCode reason;
};
using SendResult = std::variant<SendAccepted, Rejected>;

struct Delivery {
    MessageId id;
    Priority priority;
    std::string payload;
};
struct QueueEmpty {};
using ReceiveResult = std::variant<Delivery, QueueEmpty>;

using AckResult = std::variant<std::monostate, Rejected>; // monostate = OK

struct QueueStatus {
    uint32_t high, medium, low, inFlight;
};

// rawPriority: 0..2 validan, 255 = nije zadat (-> Low), sve ostalo = InvalidPriority
class IBrokerService {
public:
    virtual ~IBrokerService() = default;
    virtual SendResult send(uint8_t rawPriority, std::string payload) = 0;
    virtual ReceiveResult receive(ConsumerId consumer) = 0;
    virtual AckResult ack(MessageId id) = 0;
    virtual QueueStatus status() const = 0;
    // B poziva kad se TCP sesija Consumera zatvori ili pukne:
    // sve njegove IN_FLIGHT poruke odmah se vraćaju u READY
    virtual void releaseConsumer(ConsumerId consumer) = 0;
};

} // namespace pmq::contract
