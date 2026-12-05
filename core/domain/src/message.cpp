#include "pmq/domain/message.hpp"

#include <stdexcept>
#include <utility>

namespace pmq::domain {

Message::Message(MessageId id, Priority priority, std::string payload, Sequence seq, Millis sentAt)
    : id_(id), priority_(priority), payload_(std::move(payload)), seq_(seq), sentAt_(sentAt) {}

OrderingKey Message::orderingKey() const {
    return {priority_, sentAt_, seq_};
}

void Message::markDelivered(ConsumerId consumer, Millis now) {
    if (state_ != MessageState::Ready) {
        throw std::logic_error("markDelivered: poruka nije READY");
    }
    state_ = MessageState::InFlight;
    consumer_ = consumer;
    deliveredAt_ = now;
}

void Message::markReady() {
    if (state_ != MessageState::InFlight) {
        throw std::logic_error("markReady: poruka nije IN_FLIGHT");
    }
    state_ = MessageState::Ready;
    consumer_ = 0;
    deliveredAt_ = 0;
}

bool Message::isExpired(Millis now, Millis timeout) const {
    return state_ == MessageState::InFlight && now >= deliveredAt_ && now - deliveredAt_ >= timeout;
}

} // namespace pmq::domain
