#pragma once

#include "pmq/domain/message.hpp"
#include "pmq/domain/ports/lock.hpp"
#include "pmq/domain/ports/message_queue.hpp"

#include <array>
#include <cstddef>
#include <memory>

namespace pmq::structures {

// Red READY poruka: sopstvena jednostruko povezana lista, uvek sortirana po OrderingKey
// (prioritet ↓, sentAt ↑, seq ↑). pop() uzima glavu u O(1).
// Upis nove poruke je O(1) preko repa njene grupe prioriteta; vraćena (starija) poruka
// traži mesto prolaskom kroz svoju grupu.
// Zaključava interno preko injektovanog ILock: pozivalac ne sme već držati taj lock
// (StdMutexLock nije rekurzivan).
class SortedListQueue final : public domain::IMessageQueue {
public:
    explicit SortedListQueue(domain::ILock& lock);
    ~SortedListQueue() override;

    // Baca std::invalid_argument za nullptr, std::logic_error ako poruka nije Ready.
    void insert(std::unique_ptr<domain::Message> message) override;
    std::unique_ptr<domain::Message> pop() override;
    domain::ReadyCounts counts() const override;

private:
    struct Node {
        std::unique_ptr<domain::Message> message;
        std::unique_ptr<Node> next;
    };
    static constexpr std::size_t kPriorities = 3;

    std::unique_ptr<Node>* findLink(const domain::OrderingKey& key);
    std::unique_ptr<Node>* startLink(const domain::OrderingKey& key);
    static std::size_t slot(domain::Priority priority);

    domain::ILock& lock_;
    std::unique_ptr<Node> head_;
    // Poslednji čvor svake grupe prioriteta (nullptr ako je grupa prazna); indeks = slot().
    std::array<Node*, kPriorities> tails_{};
    std::array<std::uint32_t, kPriorities> counts_{};
};

} // namespace pmq::structures
