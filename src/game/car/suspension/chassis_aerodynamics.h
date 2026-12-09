#pragma once

#include "game/car/suspension/chassis.h"
#include <cstddef>

namespace nfs::car {
// Proven view used by 68D8E0; the full state and tuning allocations are not
// owned by this operation. Matrix, throttle, velocity, contact and speed
// are sampled at their native stages, including after callbacks.
struct __attribute__((may_alias)) AerodynamicState {
    float matrix[16];
    unsigned char unk_40[0x0c];
    float throttle;
    float velocity[3];
    unsigned char unk_5c[0x10];
    float groundContact;
    float centerOfGravity[3];
    unsigned char unk_7c[0x40];
    float speed;
};
struct __attribute__((may_alias)) AerodynamicTuning {
    unsigned char unk_00[0x10];
    float scale;
};
struct __attribute__((may_alias)) AerodynamicArguments {
    const AerodynamicState* volatile state;
    union { volatile float dragShare; volatile unsigned dragBits; };
    volatile float aeroShare;
    volatile float frontAnchorZ;
    volatile float rearAnchorZ;
    union {
        const AerodynamicTuning* volatile tuning;
        volatile float upright;
        volatile unsigned uprightBits;
    };
};
static_assert(offsetof(AerodynamicState, throttle) == 0x4c);
static_assert(offsetof(AerodynamicState, velocity) == 0x50);
static_assert(offsetof(AerodynamicState, groundContact) == 0x6c);
static_assert(offsetof(AerodynamicState, centerOfGravity) == 0x70);
static_assert(offsetof(AerodynamicState, speed) == 0xbc);
static_assert(offsetof(AerodynamicTuning, scale) == 0x10);
#if defined(__i386__)
static_assert(sizeof(AerodynamicArguments) == 0x18);
static_assert(offsetof(AerodynamicArguments, dragShare) == 4);
static_assert(offsetof(AerodynamicArguments, aeroShare) == 8);
static_assert(offsetof(AerodynamicArguments, frontAnchorZ) == 0x0c);
static_assert(offsetof(AerodynamicArguments, rearAnchorZ) == 0x10);
static_assert(offsetof(AerodynamicArguments, upright) == 0x14);
#endif
using AerodynamicsFn = decltype(Chassis::ApplyAerodynamicsEntry);
}  // namespace nfs::car
