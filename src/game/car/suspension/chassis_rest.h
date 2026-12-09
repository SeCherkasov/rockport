#pragma once

#include "game/car/suspension/chassis.h"

namespace nfs::car {
// Only the state prefix consumed by native69D120; ownership is unchanged.
struct __attribute__((may_alias)) ChassisRestState {
    unsigned char matrix[0x40];
    float dampingAxisX[3];
    float throttle;
    unsigned char unk_50[0xc];
    float unk_5c;
    float residualMotion[3];
    unsigned char unk_6c[0x10];
    float unk_7c;
    unsigned char unk_80[0x10];
    float dampingAxisY[3];
    unsigned char unk_9c[0x20];
    float speed;
    unsigned char unk_c0[4];
    unsigned char controlFlags;
};
static_assert(offsetof(ChassisRestState, dampingAxisX) == 0x40);
static_assert(offsetof(ChassisRestState, throttle) == 0x4c);
static_assert(offsetof(ChassisRestState, unk_5c) == 0x5c);
static_assert(offsetof(ChassisRestState, residualMotion) == 0x60);
static_assert(offsetof(ChassisRestState, unk_7c) == 0x7c);
static_assert(offsetof(ChassisRestState, dampingAxisY) == 0x90);
static_assert(offsetof(ChassisRestState, speed) == 0xbc);
static_assert(offsetof(ChassisRestState, controlFlags) == 0xc4);

// Native reuses the caller's state word for the rounded squared length.
union __attribute__((may_alias)) ChassisRestArgument {
    ChassisRestState* volatile state;
    volatile float squaredMotion;
    volatile unsigned bits;
};
#if defined(__i386__)
static_assert(sizeof(ChassisRestArgument) == 4);
#endif
using ChassisRestFn = decltype(Chassis::StabilizeAtRestEntry);
}  // namespace nfs::car
