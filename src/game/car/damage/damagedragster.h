#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// Complete damage owner allocated as D8 bytes by factory6BAE00.
// The Racer base construction and its inherited tail remain borrowed.
struct __attribute__((may_alias)) DamageDragster {
    union { unsigned field_0; volatile unsigned primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; volatile unsigned interfaceTable08; };
    unsigned char pad_c[0x28];
    union { void* field_34; void* volatile behaviorOwner; };
    unsigned char pad_38[0x10];
    union { void* field_48; void* volatile totalingGuard; };
    union { unsigned field_4c; volatile unsigned damageListenerTable; };
    unsigned char pad_50[0x4];
    union { unsigned field_54; volatile unsigned collisionListenerTable; };
    union { unsigned field_58; volatile unsigned eventListenerTable; };
    unsigned char pad_5c[0x4];
    union { unsigned field_60; volatile unsigned sequencerListenerTable; };
    unsigned char pad_64[0x54];
    union { unsigned field_b8; volatile unsigned tireInterfaceTable; };
    unsigned char inherited_bc[0x1c];

    static DamageDragster* NFS_THISCALL ConstructEntry(DamageDragster*, void*, void*)
        __attribute__((naked, noipa));
    unsigned CheckTotaling(void* collision);
    // Native S4 becomes the rounded magnitude cell after the vector is held.
    static unsigned NFS_THISCALL CheckTotalingEntry(DamageDragster*, unsigned)
        __attribute__((naked, noipa));
    unsigned OnCollision(void* collision) __attribute__((noipa));
    static unsigned NFS_THISCALL OnCollisionEntry(void* listener, void* collision)
        __attribute__((noipa, force_align_arg_pointer));
private:
    static DamageDragster* ConstructIncoming(DamageDragster*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned CheckTotalingIncoming(DamageDragster*, volatile unsigned&)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(sizeof(DamageDragster) == 0xd8);

static_assert(offsetof(DamageDragster, field_0) == 0x0);
static_assert(offsetof(DamageDragster, field_8) == 0x8);
static_assert(offsetof(DamageDragster, field_34) == 0x34);
static_assert(offsetof(DamageDragster, field_48) == 0x48);
static_assert(offsetof(DamageDragster, field_4c) == 0x4c);
static_assert(offsetof(DamageDragster, field_54) == 0x54);
static_assert(offsetof(DamageDragster, field_58) == 0x58);
static_assert(offsetof(DamageDragster, field_60) == 0x60);
static_assert(offsetof(DamageDragster, field_b8) == 0xb8);

}  // namespace nfs::car
