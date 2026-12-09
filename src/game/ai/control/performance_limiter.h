#pragma once

#include "core/original.h"

namespace nfs::ai {

// Borrowed scalar state used by the off-road and ramming speed controllers.
// The four incoming words are borrowed until the final publication: value may
// alias one of those words, so the numerical stages must reload them in order.
struct __attribute__((may_alias)) PerformanceLimitInputs final {
    volatile unsigned target, ceiling, rate, step;
};

struct __attribute__((may_alias)) PerformanceLimiter final {
    float value;

    static void NFS_THISCALL Update(PerformanceLimiter*, unsigned target,
        unsigned ceiling, unsigned rate, unsigned step)
        #if !defined(__x86_64__)
        __attribute__((naked, noipa))
        #endif
        ;
    static void Advance(volatile float& state, volatile PerformanceLimitInputs&);
private:
    static void UpdateBorrowed(volatile PerformanceLimiter*, volatile PerformanceLimitInputs*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(sizeof(PerformanceLimiter) == 4);

}  // namespace nfs::ai
