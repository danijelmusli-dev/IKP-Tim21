#pragma once

#include "pmq/application/broker_service.hpp"
#include "pmq/core_testing/fake_clock.hpp"
#include "pmq/core_testing/sequential_id_generator.hpp"
#include "pmq/structures/chained_in_flight_map.hpp"
#include "pmq/structures/sorted_list_queue.hpp"

#include <atomic>
#include <cstddef>
#include <cstdint>
#include <set>
#include <string>
#include <thread>
#include <utility>
#include <variant>
#include <vector>

namespace pmq::core_testing {

// Pravi red + in-flight mapa + BrokerService, sa dva odvojena lock-a (kao u Brokeru).
// LockT je StdMutexLock (Linux) ili CriticalSectionLock (Windows).
template <typename LockT> struct BrokerRig {
    LockT queueLock;
    LockT inFlightLock;
    structures::SortedListQueue queue{queueLock};
    structures::ChainedInFlightMap inFlight{inFlightLock};
    FakeClock clock{1000};
    SequentialIdGenerator ids;
    application::BrokerService broker{queue, inFlight, clock, ids};
};

struct ConcurrencyOutcome {
    std::size_t sent = 0;
    std::size_t delivered = 0;
    std::size_t duplicateIds = 0;
    std::size_t unknownPayloads = 0;
    std::size_t ackRejected = 0;
    contract::QueueStatus finalStatus{};
};

// Scenarij odbrane u procesu: više pisaca šalje, više čitača prima i potvrđuje (ACK),
// a jedna nit stalno čita status (Admin). Završava kad je svaka poslata poruka potvrđena.
template <typename LockT> class WritersAndReaders {
public:
    WritersAndReaders(BrokerRig<LockT>& rig, int writers, int perWriter, int readers)
        : rig_(rig), writers_(writers), perWriter_(perWriter), readers_(readers),
          total_(static_cast<std::size_t>(writers) * static_cast<std::size_t>(perWriter)) {}

    ConcurrencyOutcome run() {
        std::vector<std::thread> threads;
        for (int w = 0; w < writers_; ++w) {
            threads.emplace_back([this, w] { writeAll(w); });
        }
        deliveries_.resize(static_cast<std::size_t>(readers_));
        for (int r = 0; r < readers_; ++r) {
            threads.emplace_back([this, r] { readUntilDone(r); });
        }
        std::thread admin([this] { pollStatus(); });
        for (auto& thread : threads) {
            thread.join();
        }
        stopAdmin_ = true;
        admin.join();
        return summarize();
    }

private:
    static std::string payloadOf(int writer, int index) {
        return "w" + std::to_string(writer) + ":" + std::to_string(index);
    }

    void writeAll(int writer) {
        for (int i = 0; i < perWriter_; ++i) {
            // Svaki četvrti bez prioriteta (255 -> Low), ostali ciklično Low/Medium/High.
            const auto priority = static_cast<std::uint8_t>(i % 4 == 3 ? 255 : i % 3);
            rig_.broker.send(priority, payloadOf(writer, i));
            ++sent_;
        }
    }

    void readUntilDone(int reader) {
        auto& mine = deliveries_[static_cast<std::size_t>(reader)];
        while (acked_.load() < total_) {
            auto result = rig_.broker.receive(static_cast<contract::ConsumerId>(reader + 1));
            const auto* delivery = std::get_if<contract::Delivery>(&result);
            if (!delivery) {
                std::this_thread::yield();
                continue;
            }
            mine.emplace_back(delivery->id, delivery->payload);
            if (!std::holds_alternative<std::monostate>(rig_.broker.ack(delivery->id))) {
                ++ackRejected_;
            }
            ++acked_;
        }
    }

    void pollStatus() {
        while (!stopAdmin_) {
            rig_.broker.status();
            std::this_thread::yield();
        }
    }

    std::set<std::string> expectedPayloads() const {
        std::set<std::string> expected;
        for (int w = 0; w < writers_; ++w) {
            for (int i = 0; i < perWriter_; ++i) {
                expected.insert(payloadOf(w, i));
            }
        }
        return expected;
    }

    ConcurrencyOutcome summarize() {
        ConcurrencyOutcome outcome;
        outcome.sent = sent_;
        outcome.ackRejected = ackRejected_;
        outcome.finalStatus = rig_.broker.status();
        std::set<std::string> remaining = expectedPayloads();
        std::set<contract::MessageId> seenIds;
        for (const auto& mine : deliveries_) {
            for (const auto& [id, payload] : mine) {
                ++outcome.delivered;
                outcome.duplicateIds += seenIds.insert(id).second ? 0 : 1;
                outcome.unknownPayloads += remaining.erase(payload) == 1 ? 0 : 1;
            }
        }
        return outcome;
    }

    BrokerRig<LockT>& rig_;
    int writers_;
    int perWriter_;
    int readers_;
    std::size_t total_;
    std::atomic<std::size_t> sent_{0};
    std::atomic<std::size_t> acked_{0};
    std::atomic<std::size_t> ackRejected_{0};
    std::atomic<bool> stopAdmin_{false};
    std::vector<std::vector<std::pair<contract::MessageId, std::string>>> deliveries_;
};

} // namespace pmq::core_testing
