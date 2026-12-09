#pragma once

#include <cstddef>
#include "game/math/calculation.h"

namespace nfs::car {

// Actual cdecl formals at 0x006927A0. The flag word becomes the native F32
// limit/candidate scratch; the other floating arguments retain their raw bits.
struct __attribute__((may_alias)) EngineRpmDisplayArguments {
    volatile unsigned flagOrLimit;
    volatile unsigned gear;
    volatile unsigned step;
    volatile unsigned current;
    volatile unsigned target;
    volatile unsigned inertia;
};
static_assert(sizeof(EngineRpmDisplayArguments) == 24);
static_assert(offsetof(EngineRpmDisplayArguments, gear) == 4);
static_assert(offsetof(EngineRpmDisplayArguments, step) == 8);
static_assert(offsetof(EngineRpmDisplayArguments, current) == 12);
static_assert(offsetof(EngineRpmDisplayArguments, target) == 16);
static_assert(offsetof(EngineRpmDisplayArguments, inertia) == 20);

struct EngineRpmDisplay {
    static math::Calculation Smooth(EngineRpmDisplayArguments& incoming);
    static math::Calculation SmoothEntry(unsigned flag, int gear, unsigned step,
                                   unsigned current, unsigned target,
                                   unsigned inertia);
};

}  // namespace nfs::car
