#pragma once

#include "game/car/suspension/chassis_state.h"
#include <cstddef>

namespace nfs::car {
// Native6A9B40 replaces its incoming state-pointer word with rounded MPH.
union __attribute__((may_alias)) RacerWheelControlInput {
    volatile unsigned bits;
    volatile float value;
#if defined(__x86_64__)
    const ChassisState* state;
#endif
};
struct __attribute__((may_alias)) RacerWheelTuning {
    unsigned char unk_00[4];
    ChassisStateScalar span;
    ChassisStateScalar brakeBias;
};
struct __attribute__((may_alias)) RacerControlledTyre {
    unsigned char unk_00[0xc8];
    ChassisStateScalar brake;
    ChassisStateScalar handbrake;
    unsigned char unk_d0[0x18];
    ChassisStateScalar lateralBoost;
    ChassisStateScalar traction;
    ChassisStateScalar slip;
    unsigned char unk_f4[0x28];
    ChassisStateScalar upperSpan;
    ChassisStateScalar lowerSpan;
};
struct RacerWheelControlFrame {
    const ChassisState& state;
    RacerWheelControlInput& speed;
    ChassisStateScalar handbrake;
    ChassisStateScalar yaw;
    ChassisStateScalar blend;
    ChassisStateScalar brake[2];
    ChassisStateScalar yawLimit;
    ChassisStateScalar maxSlip;
    unsigned maxSlipWheel;
    RacerWheelTuning* tuning;
};
#if defined(__i386__)
static_assert(sizeof(RacerWheelControlInput) == 4);
#endif
static_assert(offsetof(RacerWheelTuning, span) == 4);
static_assert(offsetof(RacerWheelTuning, brakeBias) == 8);
static_assert(offsetof(RacerControlledTyre, brake) == 0xc8);
static_assert(offsetof(RacerControlledTyre, handbrake) == 0xcc);
static_assert(offsetof(RacerControlledTyre, lateralBoost) == 0xe8);
static_assert(offsetof(RacerControlledTyre, traction) == 0xec);
static_assert(offsetof(RacerControlledTyre, slip) == 0xf0);
static_assert(offsetof(RacerControlledTyre, upperSpan) == 0x11c);
static_assert(offsetof(RacerControlledTyre, lowerSpan) == 0x120);
}  // namespace nfs::car
