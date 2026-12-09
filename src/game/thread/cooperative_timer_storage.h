#pragma once

#include <cstddef>

#include "game/thread/cooperative_timers.h"

namespace nfs::thread::cooperative_timer_storage {

struct MainThreadCapture {
    volatile unsigned captured;
    volatile unsigned id;
    volatile unsigned handle;
};

struct RegistrationOverlap {
    void* styleHookTable;
    void* shapeAllocator;
    MainThreadCapture mainThread;
};

struct TimerRecord {
    CooperativeTimers::Callback* volatile callback;
    volatile unsigned argument;
    volatile unsigned period;
    volatile unsigned due;
    volatile unsigned running;
};

inline constexpr unsigned kCapacity = 16;
inline constexpr unsigned kOriginalStateAddress = 0x009baf64u;

struct SharedState {
    // Native registration with displacement -20 writes over these live cells.
    RegistrationOverlap overlap;
    TimerRecord records[kCapacity];
    volatile unsigned nestingDepth;
    volatile unsigned lastServiceTick;
};

static_assert(sizeof(MainThreadCapture) == 12);
static_assert(offsetof(RegistrationOverlap, styleHookTable) == 0);
static_assert(offsetof(RegistrationOverlap, shapeAllocator) == 4);
static_assert(offsetof(RegistrationOverlap, mainThread) == 8);
static_assert(sizeof(RegistrationOverlap) == 20);
static_assert(sizeof(TimerRecord) == 20);
static_assert(offsetof(TimerRecord, argument) == 4);
static_assert(offsetof(TimerRecord, period) == 8);
static_assert(offsetof(TimerRecord, due) == 12);
static_assert(offsetof(TimerRecord, running) == 16);
static_assert(offsetof(SharedState, records) == 20);
static_assert(offsetof(SharedState, nestingDepth) == 0x154);
static_assert(offsetof(SharedState, lastServiceTick) == 0x158);
static_assert(sizeof(SharedState) == 0x15c);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern SharedState nativeState;
inline constexpr auto kMainThreadHandleAddress = &nativeState.overlap.mainThread.handle;
#else
inline constexpr auto kMainThreadHandleAddress =
    kOriginalStateAddress + offsetof(SharedState, overlap) +
    offsetof(RegistrationOverlap, mainThread) + offsetof(MainThreadCapture, handle);
#endif

inline __attribute__((always_inline)) SharedState& State() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return nativeState;
#else
    return *reinterpret_cast<SharedState*>(kOriginalStateAddress);
#endif
}

}  // namespace nfs::thread::cooperative_timer_storage
