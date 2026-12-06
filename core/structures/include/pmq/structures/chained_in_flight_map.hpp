#pragma once

#include "pmq/domain/message.hpp"
#include "pmq/domain/ports/in_flight_store.hpp"
#include "pmq/domain/ports/lock.hpp"

#include <array>
#include <cstddef>
#include <cstdint>
#include <memory>

namespace pmq::structures {

// IN_FLIGHT poruke: hash mapa sa 101 bucket-om (indeks = id % 101) i ulančavanjem (chaining).
// put/take su O(1) u proseku; takeExpired/takeByConsumer prolaze kroz sve poruke.
// Zaključava interno preko injektovanog ILock: pozivalac ne sme već držati taj lock
// (StdMutexLock nije rekurzivan).
class ChainedInFlightMap final : public domain::IInFlightStore {
public:
    static constexpr std::size_t kBuckets = 101;

    explicit ChainedInFlightMap(domain::ILock& lock);
    ~ChainedInFlightMap() override;

    // Baca std::invalid_argument za nullptr, std::logic_error ako poruka nije InFlight
    // ili ako poruka sa istim id-em već postoji.
    void put(std::unique_ptr<domain::Message> message) override;
    std::unique_ptr<domain::Message> take(domain::MessageId id) override;
    domain::MessageBatch takeExpired(domain::Millis now, domain::Millis timeout) override;
    domain::MessageBatch takeByConsumer(domain::ConsumerId consumer) override;
    std::uint32_t count() const override;

private:
    struct Node {
        std::unique_ptr<domain::Message> message;
        std::unique_ptr<Node> next;
    };

    static std::size_t bucketOf(domain::MessageId id);
    // Veza na čvor sa datim id-em, ili na kraj lanca ako ga nema. Poziva se pod lockom.
    std::unique_ptr<Node>* findLink(domain::MessageId id);
    template <typename Predicate> domain::MessageBatch extractIf(Predicate matches);

    domain::ILock& lock_;
    std::array<std::unique_ptr<Node>, kBuckets> buckets_;
    std::uint32_t count_ = 0;
};

} // namespace pmq::structures
