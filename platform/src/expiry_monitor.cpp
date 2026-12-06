#include "pmq/platform/expiry_monitor.hpp"

#include "pmq/platform/win32.hpp"

#include <memory>
#include <system_error>
#include <utility>

namespace pmq::platform {
namespace {

void* createStopEvent() {
    // Ručni reset: ostaje signaliziran dok se nit ne ugasi.
    void* event = ::CreateEventW(nullptr, TRUE, FALSE, nullptr);
    if (event == nullptr) {
        throw std::system_error(static_cast<int>(::GetLastError()), std::system_category(),
                                "CreateEvent");
    }
    return event;
}

} // namespace

ExpiryMonitor::ExpiryMonitor(std::function<void()> tick, domain::Millis period)
    : tick_(std::move(tick)), period_(period), stopEvent_(createStopEvent()) {
    try {
        thread_ = std::make_unique<Win32Thread>([this] { run(); });
    } catch (...) {
        ::CloseHandle(stopEvent_); // destruktor se ne poziva kad konstruktor baci izuzetak
        throw;
    }
}

ExpiryMonitor::~ExpiryMonitor() {
    stop();
    ::CloseHandle(stopEvent_);
}

void ExpiryMonitor::stop() {
    ::SetEvent(stopEvent_);
    thread_->join();
}

// Čeka period ili signal za gašenje; tick samo kad je istekao period.
void ExpiryMonitor::run() {
    const auto wait = static_cast<DWORD>(period_);
    while (::WaitForSingleObject(stopEvent_, wait) == WAIT_TIMEOUT) {
        tick_();
    }
}

} // namespace pmq::platform
