#pragma once

#include <functional>

namespace pmq::platform {

// Nit preko CreateThread. Destruktor čeka kraj niti (WaitForSingleObject) i zatvara handle.
// Izuzetak iz tela niti poziva std::terminate, kao kod std::thread.
class Win32Thread {
public:
    // Baca std::system_error ako CreateThread ne uspe.
    explicit Win32Thread(std::function<void()> body);
    ~Win32Thread();

    Win32Thread(const Win32Thread&) = delete;
    Win32Thread& operator=(const Win32Thread&) = delete;
    Win32Thread(Win32Thread&&) = delete;
    Win32Thread& operator=(Win32Thread&&) = delete;

    bool joinable() const { return handle_ != nullptr; }
    // Čeka kraj niti; drugi poziv ne radi ništa.
    void join();

private:
    std::function<void()> body_;
    void* handle_ = nullptr; // HANDLE, bez windows.h u headeru
};

} // namespace pmq::platform
