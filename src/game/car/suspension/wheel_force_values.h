#pragma once
#include "game/car/suspension/chassis_state_values.h"
#include <cstddef>
namespace nfs::car::wheel_forces {
using Scalar = ChassisStateScalar;
using Vector = ChassisStateVector;
struct __attribute__((may_alias)) AxleAttributes {
    unsigned char unk_00[8];
    Scalar progression[2];
    volatile float travel[2];
    volatile float ride[2];
    unsigned char unk_20[0x10];
    volatile float shock[2];
    volatile float spring[2];
    unsigned char unk_40[8];
    volatile float sway[2];
    unsigned char unk_50[8];
    volatile float blowout;
};
// Both native wheel variants share this force prefix; the later free-state
// fields are distinct observations, not a claim of common complete layout.
struct __attribute__((may_alias)) Wheel {
    unsigned char unk_00[0x3c];
    Vector groundNormal;
    Scalar penetration;
    Vector worldPosition;
    unsigned char unk_58[4];
    Vector force;
    Scalar airTime;
    Vector anchor;
    Scalar compression;
    unsigned char unk_7c[0x10];
    Vector velocity;
    unsigned char unk_98[0x2c];
    Scalar placementInput;
    Scalar brake;
    Scalar handBrake;
    Scalar spin;
    Scalar freeLateral;
    Scalar grip;
    Scalar pull;
    Scalar previousSideways;
    Scalar load;
    unsigned char unk_e8[0x14];
    Scalar freeState;
    union {
        Scalar contactState;
        volatile unsigned char contactByte;
    };
    volatile unsigned char steeredContactByte;
};
struct __attribute__((may_alias)) SteeredWheel : Wheel {
    Scalar lateralInput;
};
static_assert(offsetof(AxleAttributes, progression) == 8);
static_assert(offsetof(AxleAttributes, travel) == 0x10);
static_assert(offsetof(AxleAttributes, ride) == 0x18);
static_assert(offsetof(AxleAttributes, shock) == 0x30);
static_assert(offsetof(AxleAttributes, spring) == 0x38);
static_assert(offsetof(AxleAttributes, sway) == 0x48);
static_assert(offsetof(AxleAttributes, blowout) == 0x58);
static_assert(offsetof(Wheel, groundNormal) == 0x3c);
static_assert(offsetof(Wheel, penetration) == 0x48);
static_assert(offsetof(Wheel, worldPosition) == 0x4c);
static_assert(offsetof(Wheel, force) == 0x5c);
static_assert(offsetof(Wheel, airTime) == 0x68);
static_assert(offsetof(Wheel, anchor) == 0x6c);
static_assert(offsetof(Wheel, compression) == 0x78);
static_assert(offsetof(Wheel, velocity) == 0x8c);
static_assert(offsetof(Wheel, placementInput) == 0xc4);
static_assert(offsetof(Wheel, brake) == 0xc8);
static_assert(offsetof(Wheel, handBrake) == 0xcc);
static_assert(offsetof(Wheel, spin) == 0xd0);
static_assert(offsetof(Wheel, grip) == 0xd8);
static_assert(offsetof(Wheel, pull) == 0xdc);
static_assert(offsetof(Wheel, load) == 0xe4);
static_assert(offsetof(Wheel, freeState) == 0xfc);
static_assert(offsetof(Wheel, contactByte) == 0x100);
static_assert(offsetof(Wheel, steeredContactByte) == 0x104);
static_assert(sizeof(Wheel) == 0x108);
static_assert(sizeof(SteeredWheel) == 0x10c);
} // namespace nfs::car::wheel_forces
