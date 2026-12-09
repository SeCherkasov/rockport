#pragma once

#include "game/car/suspension/suspensionspline.h"
#include "game/car/suspension/chassis_state.h"

namespace nfs::car {
// Native691860 holds the initial source, then reuses its physical first word
// for magnitude and upper-bound scratch. The two pointer words stay borrowed.
union __attribute__((may_alias)) SuspensionSteeringSource {
    ChassisState* volatile source;
    volatile unsigned bits;
    volatile float value;
};
struct __attribute__((may_alias)) SuspensionSteeringArguments {
    SuspensionSteeringSource first;
    float* volatile scratch;
    float* volatile output;
};
#if defined(__i386__)
static_assert(sizeof(SuspensionSteeringArguments) == 12);
static_assert(offsetof(SuspensionSteeringArguments, scratch) == 4);
static_assert(offsetof(SuspensionSteeringArguments, output) == 8);
#endif
} // namespace nfs::car
