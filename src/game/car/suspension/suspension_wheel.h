#pragma once

#include "core/original.h"
#include "game/car/suspension/chassis_state_values.h"
#if defined(__i386__)
#include "game/car/suspension/chassis_state.h"
#endif
#include <cstddef>

namespace nfs::world { struct WorldQueryScene; }
namespace nfs::car {
struct WheelContactEnvironment;
// The four physical incoming words. The load word becomes magnitude scratch;
// the final word is part of the entry ABI and is not read by this operation.
struct __attribute__((may_alias)) WheelConfigureArguments {
    ChassisStateScalar sideways;
    ChassisStateScalar rolling;
    ChassisStateScalar loadOrMagnitude;
    volatile unsigned step;
};
static_assert(sizeof(WheelConfigureArguments) == 16);
static_assert(offsetof(WheelConfigureArguments, rolling) == 4);
static_assert(offsetof(WheelConfigureArguments, loadOrMagnitude) == 8);
static_assert(offsetof(WheelConfigureArguments, step) == 12);

union __attribute__((may_alias)) WheelPlacementWord {
    const void* volatile pointer;
    ChassisStateScalar scalar;
    volatile unsigned bits;
    volatile unsigned char byte[4];
};
// Original nine words; words 3, 4 and 5 become F32 scratch in that order.
struct __attribute__((may_alias)) WheelPlacementArguments {
    const void* volatile spin;
    const void* volatile linearVelocity;
    WheelPlacementWord matrixOrSink;
    WheelPlacementWord centreOrSpeedSquared;
    ChassisStateScalar scaleOrHalfTravel;
    ChassisStateScalar extra;
    WheelPlacementWord snap;
#if defined(__i386__)
    volatile unsigned mode;
#else
    const world::WorldQueryScene* volatile bodyWorld;
#endif
    ChassisStateScalar travel;
};
#if defined(__i386__)
static_assert(sizeof(WheelPlacementArguments) == 36);
static_assert(offsetof(WheelPlacementArguments, matrixOrSink) == 8);
static_assert(offsetof(WheelPlacementArguments, centreOrSpeedSquared) == 12);
static_assert(offsetof(WheelPlacementArguments, scaleOrHalfTravel) == 16);
static_assert(offsetof(WheelPlacementArguments, extra) == 20);
static_assert(offsetof(WheelPlacementArguments, snap) == 24);
static_assert(offsetof(WheelPlacementArguments, mode) == 28);
static_assert(offsetof(WheelPlacementArguments, travel) == 32);
#endif

// Observed wheel prefix through contact load, not a complete lifetime/size
// contract. The alternate raw names preserve the force pass's publications.
struct __attribute__((may_alias)) SuspensionWheel {
    using Scalar = ChassisStateScalar;
    using Vector = ChassisStateVector;
    unsigned char unk_00[0x34];
    Scalar probeRange;
    volatile unsigned surfaceKey;
    Vector groundNormal;
    Scalar penetration;
    Vector worldPosition;
    unsigned char unk_58[4];
    Vector force;
    Scalar airTime;
    Vector anchor;
    Scalar compression;
    Vector worldOffset;
    unsigned char unk_88[4];
    Vector velocity;
    unsigned char unk_98[0x2c];
    volatile unsigned char locked;
    unsigned char unk_c5[3];
    Scalar rollingOffset;
    Scalar radius;
    union { Scalar angularVelocity; volatile unsigned lockedInput; };
    union { Scalar rollingResidual; volatile unsigned freeSideInput; };
    Scalar previousRolling;
    union { Scalar slipAngle; volatile unsigned freeRollingInput; };
    Scalar previousLateral;
    Scalar load;

#if defined(__i386__)
    unsigned char PlaceContact(WheelPlacementArguments& arguments);
#else
    unsigned char PlaceContact(WheelPlacementArguments&,WheelContactEnvironment&);
#endif
#if defined(__i386__)
    static unsigned char NFS_THISCALL PlaceContactEntry(void*, const void*, const void*,
        const void*, const void*, unsigned, unsigned, unsigned, unsigned, float);
#endif
    void ConfigureContact(WheelConfigureArguments& arguments);
    static void NFS_THISCALL ConfigureContactEntry(void*, float, float, float, unsigned);
private:
    void PublishPlacement(WheelPlacementArguments& arguments);
    void UpdateRollingResponse(WheelConfigureArguments& arguments);
};
static_assert(offsetof(SuspensionWheel, probeRange) == 0x34);
static_assert(offsetof(SuspensionWheel, surfaceKey) == 0x38);
static_assert(offsetof(SuspensionWheel, worldOffset) == 0x7c);
static_assert(offsetof(SuspensionWheel, groundNormal) == 0x3c);
static_assert(offsetof(SuspensionWheel, penetration) == 0x48);
static_assert(offsetof(SuspensionWheel, worldPosition) == 0x4c);
static_assert(offsetof(SuspensionWheel, force) == 0x5c);
static_assert(offsetof(SuspensionWheel, airTime) == 0x68);
static_assert(offsetof(SuspensionWheel, anchor) == 0x6c);
static_assert(offsetof(SuspensionWheel, compression) == 0x78);
static_assert(offsetof(SuspensionWheel, velocity) == 0x8c);
static_assert(offsetof(SuspensionWheel, locked) == 0xc4);
static_assert(offsetof(SuspensionWheel, rollingOffset) == 0xc8);
static_assert(offsetof(SuspensionWheel, radius) == 0xcc);
static_assert(offsetof(SuspensionWheel, angularVelocity) == 0xd0);
static_assert(offsetof(SuspensionWheel, lockedInput) == 0xd0);
static_assert(offsetof(SuspensionWheel, rollingResidual) == 0xd4);
static_assert(offsetof(SuspensionWheel, freeSideInput) == 0xd4);
static_assert(offsetof(SuspensionWheel, previousRolling) == 0xd8);
static_assert(offsetof(SuspensionWheel, slipAngle) == 0xdc);
static_assert(offsetof(SuspensionWheel, freeRollingInput) == 0xdc);
static_assert(offsetof(SuspensionWheel, previousLateral) == 0xe0);
static_assert(offsetof(SuspensionWheel, load) == 0xe4);
static_assert(sizeof(SuspensionWheel) == 0xe8);
} // namespace nfs::car
