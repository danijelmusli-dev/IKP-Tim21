#pragma once

#include "pmq/domain/types.hpp"
#include "pmq/platform/win32_thread.hpp"

#include <functional>
#include <memory>

namespace pmq::platform {

// Pozadinska nit koja na svakih period ms poziva tick (u Brokeru: BrokerService::requeueExpired).
// Preko CreateThread (Win32Thread) i Win32 event-a za gašenje: destruktor budi nit odmah,
// ne čeka istek perioda. tick ne sme da baci izuzetak (std::terminate, kao kod Win32Thread).
class ExpiryMonitor {
public:
    static constexpr domain::Millis kDefaultPeriod = 1000;

    // Nit startuje odmah. Baca std::system_error ako event ili nit ne uspeju.
    explicit ExpiryMonitor(std::function<void()> tick, domain::Millis period = kDefaultPeriod);
    ~ExpiryMonitor();

    ExpiryMonitor(const ExpiryMonitor&) = delete;
    ExpiryMonitor& operator=(const ExpiryMonitor&) = delete;
    ExpiryMonitor(ExpiryMonitor&&) = delete;
    ExpiryMonitor& operator=(ExpiryMonitor&&) = delete;

    // Gasi nit i čeka je; drugi poziv ne radi ništa.
    void stop();

private:
    void run();

    std::function<void()> tick_;
    domain::Millis period_;
    void* stopEvent_ = nullptr;           // HANDLE, bez windows.h u headeru
    std::unique_ptr<Win32Thread> thread_; // poslednji član: startuje tek kad je sve ostalo spremno
};

} // namespace pmq::platform
