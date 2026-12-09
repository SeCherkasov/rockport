#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/world/collision/world_connection_reference.h"

namespace nfs::camera {
struct DriveMoverPrefix;
struct DriveConstructionArguments { void* parameters; void* owner; };
static_assert(sizeof(DriveConstructionArguments) == 8);

// The 0x7C allocation extent is shared by factory485BA0 and scalar484140.
// The four words at34..43 are the accepted WorldConnectionReference overlay.
struct __attribute__((may_alias)) CDActionDrive {
    unsigned volatile vtable;
    unsigned char unk_04[0x14];
    unsigned volatile holderTable;
    void* volatile holderList;
    unsigned volatile listenerTable;
    unsigned volatile pairTable;
    void* volatile field_28; // action
    void* volatile helper;
    DriveMoverPrefix* volatile mover;
    unsigned volatile referenceId;
    void* volatile field_38; // reference.record
    const float* volatile field_3c; // reference.firstInterior
    unsigned volatile field_40; // reference.secondInterior, passed raw
    void* volatile field_44; // owner
    void* volatile attachments;
    void* volatile field_4c; // held car
    volatile float field_50;
    volatile int field_54;
    volatile float field_58, field_5c, field_60, field_64, field_68, field_6c;
    volatile unsigned char field_70;
    unsigned char unk_71[3];
    void* volatile steeringIdentity;
    volatile unsigned subscription;

    static __attribute__((noipa)) CDActionDrive* MakeForRegistered(void* parameters);
    static CDActionDrive* ConstructArguments(CDActionDrive*, const volatile DriveConstructionArguments&);
    static void Destroy(CDActionDrive*);
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);
    void UpdateArguments(const volatile float& actualDelta);
    void AcquireCar();
    void ForgetArguments(void* const volatile& actualTarget);
    static void ReleaseCar(CDActionDrive*);
    void Reset();
    unsigned GetMover() const;
    world::WorldConnectionReference& Reference();
};
static_assert(sizeof(void*) == 4 && alignof(CDActionDrive) == 4);
static_assert(offsetof(CDActionDrive, holderTable) == 0x18);
static_assert(offsetof(CDActionDrive, holderList) == 0x1c);
static_assert(offsetof(CDActionDrive, listenerTable) == 0x20);
static_assert(offsetof(CDActionDrive, pairTable) == 0x24);
static_assert(offsetof(CDActionDrive, field_28) == 0x28);
static_assert(offsetof(CDActionDrive, helper) == 0x2c);
static_assert(offsetof(CDActionDrive, mover) == 0x30);
static_assert(offsetof(CDActionDrive, referenceId) == 0x34);
static_assert(offsetof(CDActionDrive, field_38) == 0x38);
static_assert(offsetof(CDActionDrive, field_3c) == 0x3c);
static_assert(offsetof(CDActionDrive, field_40) == 0x40);
static_assert(sizeof(world::WorldConnectionReference) == 0x10);
static_assert(offsetof(CDActionDrive, field_44) == 0x44);
static_assert(offsetof(CDActionDrive, attachments) == 0x48);
static_assert(offsetof(CDActionDrive, field_4c) == 0x4c);
static_assert(offsetof(CDActionDrive, field_50) == 0x50);
static_assert(offsetof(CDActionDrive, field_54) == 0x54);
static_assert(offsetof(CDActionDrive, field_58) == 0x58);
static_assert(offsetof(CDActionDrive, field_5c) == 0x5c);
static_assert(offsetof(CDActionDrive, field_60) == 0x60);
static_assert(offsetof(CDActionDrive, field_64) == 0x64);
static_assert(offsetof(CDActionDrive, field_68) == 0x68);
static_assert(offsetof(CDActionDrive, field_6c) == 0x6c);
static_assert(offsetof(CDActionDrive, field_70) == 0x70);
static_assert(offsetof(CDActionDrive, steeringIdentity) == 0x74);
static_assert(offsetof(CDActionDrive, subscription) == 0x78);
static_assert(sizeof(CDActionDrive) == 0x7c);
extern "C" CDActionDrive* NFS_THISCALL DriveConstructArguments(CDActionDrive*, const volatile DriveConstructionArguments&);
extern "C" void NFS_THISCALL DriveUpdateArguments(CDActionDrive*, const volatile float&);
extern "C" void NFS_THISCALL DriveForgetArguments(CDActionDrive*, void* const volatile&);
} // namespace nfs::camera
