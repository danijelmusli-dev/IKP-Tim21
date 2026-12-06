#include "pmq/structures/chained_in_flight_map.hpp"

#include "pmq/domain/scoped_lock.hpp"

#include <stdexcept>
#include <utility>

namespace pmq::structures {

ChainedInFlightMap::ChainedInFlightMap(domain::ILock& lock) : lock_(lock) {}

// Iterativno: podrazumevani destruktor bi rekurzivno brisao lanac unique_ptr-ova
// i za dugačak lanac prelio stek.
ChainedInFlightMap::~ChainedInFlightMap() {
    for (auto& bucket : buckets_) {
        while (bucket) {
            bucket = std::move(bucket->next);
        }
    }
}

void ChainedInFlightMap::put(std::unique_ptr<domain::Message> message) {
    if (!message) {
        throw std::invalid_argument("ChainedInFlightMap::put: nullptr");
    }
    if (message->state() != domain::MessageState::InFlight) {
        throw std::logic_error("ChainedInFlightMap::put: poruka nije InFlight");
    }
    const domain::MessageId id = message->id();

    domain::ScopedLock guard(lock_);
    std::unique_ptr<Node>* link = findLink(id);
    if (*link) {
        throw std::logic_error("ChainedInFlightMap::put: id vec postoji");
    }
    auto node = std::make_unique<Node>();
    node->message = std::move(message);
    node->next = std::move(buckets_[bucketOf(id)]);
    buckets_[bucketOf(id)] = std::move(node);
    ++count_;
}

std::unique_ptr<domain::Message> ChainedInFlightMap::take(domain::MessageId id) {
    domain::ScopedLock guard(lock_);
    std::unique_ptr<Node>* link = findLink(id);
    if (!*link) {
        return nullptr;
    }
    std::unique_ptr<Node> node = std::move(*link);
    *link = std::move(node->next);
    --count_;
    return std::move(node->message);
}

domain::MessageBatch ChainedInFlightMap::takeExpired(domain::Millis now, domain::Millis timeout) {
    domain::ScopedLock guard(lock_);
    return extractIf(
        [now, timeout](const domain::Message& message) { return message.isExpired(now, timeout); });
}

domain::MessageBatch ChainedInFlightMap::takeByConsumer(domain::ConsumerId consumer) {
    domain::ScopedLock guard(lock_);
    return extractIf(
        [consumer](const domain::Message& message) { return message.consumer() == consumer; });
}

std::uint32_t ChainedInFlightMap::count() const {
    domain::ScopedLock guard(lock_);
    return count_;
}

std::size_t ChainedInFlightMap::bucketOf(domain::MessageId id) {
    return static_cast<std::size_t>(id) % kBuckets;
}

std::unique_ptr<ChainedInFlightMap::Node>* ChainedInFlightMap::findLink(domain::MessageId id) {
    std::unique_ptr<Node>* link = &buckets_[bucketOf(id)];
    while (*link && (*link)->message->id() != id) {
        link = &(*link)->next;
    }
    return link;
}

// Vadi sve poruke za koje matches vrati true; redosled u rezultatu nije bitan
// (red ih ponovo sortira). Poziva se pod lockom.
template <typename Predicate>
domain::MessageBatch ChainedInFlightMap::extractIf(Predicate matches) {
    domain::MessageBatch taken;
    for (auto& bucket : buckets_) {
        std::unique_ptr<Node>* link = &bucket;
        while (*link) {
            if (!matches(*(*link)->message)) {
                link = &(*link)->next;
                continue;
            }
            std::unique_ptr<Node> node = std::move(*link);
            *link = std::move(node->next);
            taken.push_back(std::move(node->message));
            --count_;
        }
    }
    return taken;
}

} // namespace pmq::structures
