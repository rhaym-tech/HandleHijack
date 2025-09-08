#pragma once
#include "includes.h"

struct HandleGuard {
    HANDLE h{ nullptr };

    HandleGuard() = default;
    explicit HandleGuard(HANDLE handle) : h(handle) {}

    ~HandleGuard() {
        if (h && h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
        }
    }

    HandleGuard(const HandleGuard&) = delete;
    HandleGuard& operator=(const HandleGuard&) = delete;
    HandleGuard(HandleGuard&& other) noexcept : h(other.h) { other.h = nullptr; }
    HandleGuard& operator=(HandleGuard&& other) noexcept {
        if (this != &other) {
            reset();
            h = other.h;
            other.h = nullptr;
        }
        return *this;
    }

    void reset(HANDLE newHandle = nullptr) {
        if (h && h != INVALID_HANDLE_VALUE) {
            CloseHandle(h);
        }
        h = newHandle;
    }

    HANDLE get() const { return h; }
    HANDLE* put() { reset(); return &h; }
    operator HANDLE() const { return h; }

    HANDLE release() {
        HANDLE temp = h;
        h = nullptr;
        return temp;
    }
};