#pragma once
#include "game/car/suspension/chassis_state_values.h"
#include "game/math/calculation.h"
#include "core/original.h"
#include <cstddef>
namespace nfs::car {
struct ChassisState;
struct __attribute__((may_alias)) SimpleDriveAttributes {
    unsigned char unk_00[0x70];
    volatile float frontFraction;
};
// Pointer-free numeric prefix of the real simple wheel. The force pass and
// the drive pass intentionally retain their distinct field names/views.
struct __attribute__((may_alias)) SimpleDriveWheel {
    unsigned char unk_00[0x78];
    ChassisStateScalar support;
    unsigned char unk_7c[0x64];
    ChassisStateScalar torque, traction;
    unsigned char unk_e8[0x24];
    volatile unsigned char torqueLocked, marked;
};
struct SimpleDriveInput;
struct SimpleDriveInputTable {
    void* unk_00[8];
    math::Calculation NFS_THISCALL (*read)(SimpleDriveInput*);
};
struct SimpleDriveInput {
    SimpleDriveInputTable* volatile table;
};
struct SimpleDriveTorque {
    SimpleDriveInput* volatile input;
    const SimpleDriveAttributes* volatile attributes;
    SimpleDriveWheel* volatile wheels[4];
    void Distribute(ChassisState&);
    static void Entry(void*, void*);
};
static_assert(offsetof(SimpleDriveWheel, support) == 0x78);
static_assert(offsetof(SimpleDriveWheel, torque) == 0xe0);
static_assert(offsetof(SimpleDriveWheel, traction) == 0xe4);
static_assert(offsetof(SimpleDriveWheel, torqueLocked) == 0x10c);
static_assert(offsetof(SimpleDriveWheel, marked) == 0x10d);
static_assert(offsetof(SimpleDriveAttributes, frontFraction) == 0x70);
} // namespace nfs::car
