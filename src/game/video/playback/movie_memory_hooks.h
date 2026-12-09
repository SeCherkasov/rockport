#pragma once

#include <cstddef>

namespace nfs::video {

// Published by the frontend for the video library and its allocation relays.
// The legacy call sites preserve their own signatures for these ABI words.
struct MovieMemoryHooks {
    unsigned allocation;
    unsigned release;
    unsigned context;
};

static_assert(offsetof(MovieMemoryHooks, allocation) == 0);
static_assert(offsetof(MovieMemoryHooks, release) == 4);
static_assert(offsetof(MovieMemoryHooks, context) == 8);
static_assert(sizeof(MovieMemoryHooks) == 12);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern MovieMemoryHooks movieMemoryHooks __asm__("movieMemoryHooks");
#endif

inline MovieMemoryHooks& MovieMemoryHookState() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return movieMemoryHooks;
#else
    return *reinterpret_cast<MovieMemoryHooks*>(0x00909e54u);
#endif
}

template<class Function>
inline Function* MovieAllocationHook() {
    return reinterpret_cast<Function*>(MovieMemoryHookState().allocation);
}

template<class Function>
inline Function* MovieReleaseHook() {
    return reinterpret_cast<Function*>(MovieMemoryHookState().release);
}

inline const volatile MovieMemoryHooks& LiveMovieMemoryHooks() {
    return MovieMemoryHookState();
}

}  // namespace nfs::video
