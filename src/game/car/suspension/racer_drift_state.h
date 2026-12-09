#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::car {
// Native 6A9760 holds the original state pointer, then publishes steering and
// slip radians into this actual incoming word. Ordinary callers use a local.
union __attribute__((may_alias)) RacerDriftInput {
    volatile unsigned bits;
    volatile float value;
};
static_assert(sizeof(RacerDriftInput) == 4);

struct DriftPlayer;
struct DriftVehicleOwner;
struct DriftRigidBody;
struct DriftOwnerTable {
    unsigned unk_00[8];
    DriftPlayer* NFS_THISCALL (*Player)(DriftVehicleOwner*);
};
struct DriftVehicleOwner { DriftOwnerTable* volatile table; };
struct DriftPlayerTable {
    unsigned unk_00[19];
    void NFS_THISCALL (*ChargeGameBreaker)(DriftPlayer*, float);
};
struct DriftPlayer { DriftPlayerTable* volatile table; };
struct DriftRigidBodyTable {
    unsigned unk_00[37];
    void NFS_THISCALL (*ApplyTorque)(DriftRigidBody*, const float*);
};
struct DriftRigidBody { DriftRigidBodyTable* volatile table; };
struct __attribute__((may_alias)) DriftTyre {
    unsigned char unk_00[0x12c];
    volatile float lateralScale;
};
static_assert(offsetof(DriftOwnerTable, Player) == 0x20);
static_assert(offsetof(DriftPlayerTable, ChargeGameBreaker) == 0x4c);
static_assert(offsetof(DriftRigidBodyTable, ApplyTorque) == 0x94);
static_assert(offsetof(DriftTyre, lateralScale) == 0x12c);
}  // namespace nfs::car
