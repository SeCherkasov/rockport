#pragma once

#include <cstddef>

#include "game/runtime/diagnostics/stack_cookie.h"

namespace nfs::str::format {

template <class Storage>
class alignas(4) GuardedFormatScratch final {
public:
    GuardedFormatScratch() : cookie_(runtime::StackCookie::Capture()) {}

    Storage& Buffer() { return buffer_; }

    int PreserveResult(int written) {
        static_assert(alignof(GuardedFormatScratch) == 4);
        static_assert(offsetof(GuardedFormatScratch, cookie_) == sizeof(Storage));
        // Keep the buffer and its trailing /GS cookie in one stack object.
        __asm__ volatile("" : "+m"(*this));
        return __builtin_bit_cast(int, runtime::StackCookie::PreserveReply(
            cookie_, static_cast<unsigned>(written)));
    }

private:
    Storage buffer_;
    volatile unsigned cookie_;
};

}  // namespace nfs::str::format
