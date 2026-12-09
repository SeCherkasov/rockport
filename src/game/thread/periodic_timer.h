#pragma once

#include <cstddef>

namespace nfs::thread {

using PeriodicTimerCallback = void();

struct __attribute__((may_alias)) TimerWordPair {
    unsigned volatile low;
    unsigned volatile high;
};

namespace periodic_timer_detail {
// Eight callback slots followed by the live rate and two wrapping counters.
struct __attribute__((may_alias)) PeriodicTimerActivity {
    PeriodicTimerCallback* volatile callbacks[8];
    int volatile rate;
    unsigned volatile ticks;
    unsigned volatile totalTicks;
};

static_assert(sizeof(TimerWordPair) == 8);
static_assert(offsetof(PeriodicTimerActivity, rate) == 32);
static_assert(offsetof(PeriodicTimerActivity, ticks) == 36);
static_assert(offsetof(PeriodicTimerActivity, totalTicks) == 40);
static_assert(sizeof(PeriodicTimerActivity) == 44);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
extern PeriodicTimerActivity activity;
#endif

inline __attribute__((always_inline)) PeriodicTimerActivity& Activity() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return activity;
#else
    return *reinterpret_cast<PeriodicTimerActivity*>(0x009bb10cu);
#endif
}

}  // namespace periodic_timer_detail

class PeriodicTimer {
public:
    // The native entry borrows its actual incoming rate cell until creation.
    static int __attribute__((naked, noipa)) Start(int rate);
    static int Run();
    static void* Stop();
    static void AddCallback(PeriodicTimerCallback* callback);
    static void RemoveCallback(PeriodicTimerCallback* callback);
    static unsigned Rate();
    static unsigned Ticks();
    // Borrowed cells keep each consumer's load at the original point of use.
    static __attribute__((always_inline)) const volatile int& RateCell() {
        return periodic_timer_detail::Activity().rate;
    }
    static __attribute__((always_inline)) const volatile unsigned& TicksCell() {
        return periodic_timer_detail::Activity().ticks;
    }
    static __attribute__((always_inline)) const volatile unsigned& TotalTicksCell() {
        return periodic_timer_detail::Activity().totalTicks;
    }
    static unsigned __attribute__((naked, noipa)) SleepTicks(int ticks);
};

}  // namespace nfs::thread
