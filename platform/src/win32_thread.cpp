#include "pmq/platform/win32_thread.hpp"

#include "pmq/platform/win32.hpp"

#include <exception>
#include <system_error>
#include <utility>

namespace pmq::platform {
namespace {

DWORD WINAPI runBody(LPVOID param) {
    auto* body = static_cast<std::function<void()>*>(param);
    try {
        (*body)();
    } catch (...) {
        std::terminate();
    }
    return 0;
}

} // namespace

Win32Thread::Win32Thread(std::function<void()> body) : body_(std::move(body)) {
    handle_ = ::CreateThread(nullptr, 0, &runBody, &body_, 0, nullptr);
    if (handle_ == nullptr) {
        throw std::system_error(static_cast<int>(::GetLastError()), std::system_category(),
                                "CreateThread");
    }
}

Win32Thread::~Win32Thread() {
    join();
}

void Win32Thread::join() {
    if (handle_ == nullptr) {
        return;
    }
    ::WaitForSingleObject(handle_, INFINITE);
    ::CloseHandle(handle_);
    handle_ = nullptr;
}

} // namespace pmq::platform
