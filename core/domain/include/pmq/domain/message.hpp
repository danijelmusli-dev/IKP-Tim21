#pragma once

#include "pmq/domain/ordering_key.hpp"
#include "pmq/domain/types.hpp"

#include <string>

namespace pmq::domain {

enum class MessageState { Ready, InFlight };

// Poruka u brokeru. Životni ciklus: Ready -> InFlight -> (ACK: brisanje | timeout/prekid: Ready).
// Vraćanje u Ready čuva seq i sentAt, pa poruka zauzima isto mesto u redu.
class Message {
public:
    Message(MessageId id, Priority priority, std::string payload, Sequence seq, Millis sentAt);

    MessageId id() const { return id_; }
    Priority priority() const { return priority_; }
    const std::string& payload() const { return payload_; }
    Sequence seq() const { return seq_; }
    Millis sentAt() const { return sentAt_; }
    MessageState state() const { return state_; }
    // Važe samo u stanju InFlight.
    ConsumerId consumer() const { return consumer_; }
    Millis deliveredAt() const { return deliveredAt_; }

    OrderingKey orderingKey() const;

    // Ready -> InFlight; baca std::logic_error ako poruka nije Ready.
    void markDelivered(ConsumerId consumer, Millis now);
    // InFlight -> Ready; baca std::logic_error ako poruka nije InFlight.
    void markReady();
    // true ako je poruka InFlight najmanje timeout milisekundi.
    bool isExpired(Millis now, Millis timeout) const;

private:
    MessageId id_;
    Priority priority_;
    std::string payload_;
    Sequence seq_;
    Millis sentAt_;
    MessageState state_ = MessageState::Ready;
    ConsumerId consumer_ = 0;
    Millis deliveredAt_ = 0;
};

} // namespace pmq::domain
