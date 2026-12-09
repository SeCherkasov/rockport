#pragma once

#if defined(__i386__)
#include "game/car/suspension/chassis.h"
#else
#include "core/original.h"
#include <cstddef>
#endif
#include "game/car/suspension/chassis_state_values.h"

namespace nfs::world { struct WorldQueryScene; }
namespace nfs::car {
// Borrowed state-gathering result: the numeric prefix ends at +0xD8. The
// original final word is a world-piece pointer; native code carries its scene
// with a full process pointer. This view does not establish record ownership.
struct __attribute__((may_alias)) ChassisState {
    unsigned char matrix[0x30];
    ChassisStateVector position;
    ChassisStateScalar positionW;
    ChassisStateVector dampingAxisX;
    ChassisStateScalar throttle;
    ChassisStateVector worldAxisX;
    ChassisStateScalar brake;
    ChassisStateVector residualMotion;
    ChassisStateScalar selectedWheelFraction;
    ChassisStateVector driveVector;
    ChassisStateScalar stopInput;
    ChassisStateVector bodyVector;
    ChassisStateScalar steering;
    ChassisStateVector dampingAxisY;
    ChassisStateScalar heading;
    ChassisStateVector actuatorVector;
    ChassisStateScalar bodyAmount;
    ChassisStateVector transformedDrive;
    ChassisStateScalar speed;
    ChassisStateScalar step;
    volatile unsigned controlFlags;
    volatile unsigned short chassisCode;
    volatile unsigned short chassisMode;
    volatile unsigned short optionalCode;
    volatile unsigned short contactMask;
    ChassisStateScalar optionalAmount;
    ChassisStateScalar optionalScale;
#if defined(__i386__)
    volatile unsigned bodyWord;
#else
    const world::WorldQueryScene* volatile bodyWorld;
#endif
};
#if defined(__i386__)
static_assert(sizeof(ChassisState) == 0xdc);
#else
static_assert(sizeof(ChassisState) == 0xe0);
#endif
static_assert(offsetof(ChassisState, position) == 0x30);
static_assert(offsetof(ChassisState, dampingAxisX) == 0x40);
static_assert(offsetof(ChassisState, worldAxisX) == 0x50);
static_assert(offsetof(ChassisState, residualMotion) == 0x60);
static_assert(offsetof(ChassisState, selectedWheelFraction) == 0x6c);
static_assert(offsetof(ChassisState, driveVector) == 0x70);
static_assert(offsetof(ChassisState, bodyVector) == 0x80);
static_assert(offsetof(ChassisState, dampingAxisY) == 0x90);
static_assert(offsetof(ChassisState, heading) == 0x9c);
static_assert(offsetof(ChassisState, actuatorVector) == 0xa0);
static_assert(offsetof(ChassisState, bodyAmount) == 0xac);
static_assert(offsetof(ChassisState, transformedDrive) == 0xb0);
static_assert(offsetof(ChassisState, speed) == 0xbc);
static_assert(offsetof(ChassisState, step) == 0xc0);
static_assert(offsetof(ChassisState, controlFlags) == 0xc4);
static_assert(offsetof(ChassisState, contactMask) == 0xce);
#if defined(__i386__)
static_assert(offsetof(ChassisState, bodyWord) == 0xd8);
#else
static_assert(offsetof(ChassisState, bodyWorld) == 0xd8);
#endif

// Both physical incoming words are reused by native69D4D0 as scratch.
struct __attribute__((may_alias)) ChassisStateArguments {
    ChassisStateScalar first;
    union {
        ChassisState* volatile state;
        volatile unsigned secondBits;
    };
};
#if defined(__i386__)
static_assert(sizeof(ChassisStateArguments) == 8);
static_assert(offsetof(ChassisStateArguments, state) == 4);
#endif
}  // namespace nfs::car
