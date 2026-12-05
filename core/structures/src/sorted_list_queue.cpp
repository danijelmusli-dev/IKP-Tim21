#include "pmq/structures/sorted_list_queue.hpp"

#include "pmq/domain/scoped_lock.hpp"

#include <stdexcept>
#include <utility>

namespace pmq::structures {

SortedListQueue::SortedListQueue(domain::ILock& lock) : lock_(lock) {}

// Iterativno: podrazumevani destruktor bi rekurzivno brisao lanac unique_ptr-ova
// i za dugačak red prelio stek.
SortedListQueue::~SortedListQueue() {
    while (head_) {
        head_ = std::move(head_->next);
    }
}

void SortedListQueue::insert(std::unique_ptr<domain::Message> message) {
    if (!message) {
        throw std::invalid_argument("SortedListQueue::insert: nullptr");
    }
    if (message->state() != domain::MessageState::Ready) {
        throw std::logic_error("SortedListQueue::insert: poruka nije Ready");
    }
    const domain::OrderingKey key = message->orderingKey();
    const std::size_t group = slot(key.priority);

    domain::ScopedLock guard(lock_);
    std::unique_ptr<Node>* link = findLink(key);
    auto node = std::make_unique<Node>();
    node->message = std::move(message);
    node->next = std::move(*link);
    *link = std::move(node);

    Node* inserted = link->get();
    if (!inserted->next || inserted->next->message->priority() != key.priority) {
        tails_[group] = inserted;
    }
    ++counts_[group];
}

std::unique_ptr<domain::Message> SortedListQueue::pop() {
    domain::ScopedLock guard(lock_);
    if (!head_) {
        return nullptr;
    }
    std::unique_ptr<Node> node = std::move(head_);
    head_ = std::move(node->next);
    const std::size_t group = slot(node->message->priority());
    if (tails_[group] == node.get()) {
        tails_[group] = nullptr;
    }
    --counts_[group];
    return std::move(node->message);
}

domain::ReadyCounts SortedListQueue::counts() const {
    domain::ScopedLock guard(lock_);
    return {counts_[slot(domain::Priority::High)], counts_[slot(domain::Priority::Medium)],
            counts_[slot(domain::Priority::Low)]};
}

// Prva veza čiji čvor ne prethodi ključu (posle svih jednakih i prethodnih).
std::unique_ptr<SortedListQueue::Node>* SortedListQueue::findLink(const domain::OrderingKey& key) {
    std::unique_ptr<Node>* link = startLink(key);
    while (*link && (*link)->message->orderingKey().precedes(key)) {
        link = &(*link)->next;
    }
    return link;
}

// Odakle krenuti: iza repa sopstvene grupe ako mu ključ sledi (nova poruka, O(1)),
// inače iza repa najbliže više neprazne grupe, inače od glave.
std::unique_ptr<SortedListQueue::Node>* SortedListQueue::startLink(const domain::OrderingKey& key) {
    const std::size_t group = slot(key.priority);
    Node* own = tails_[group];
    if (own && own->message->orderingKey().precedes(key)) {
        return &own->next;
    }
    for (std::size_t higher = group + 1; higher < kPriorities; ++higher) {
        if (tails_[higher]) {
            return &tails_[higher]->next;
        }
    }
    return &head_;
}

std::size_t SortedListQueue::slot(domain::Priority priority) {
    return static_cast<std::size_t>(priority);
}

} // namespace pmq::structures
