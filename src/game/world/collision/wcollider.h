#pragma once
#if !defined(__i386__)
#include "game/world/collision/collider_queries.h"
#else

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

// WCollider, as its methods read it. Offsets are from the bodies at
// 0x00782A30, 0x00783730, 0x00787420, 0x00789EC0; +0x40/+0x44 and +0x50/+0x54
// are the two counted ranges queried by IsEmpty. Construction preserves the
// allocator-owned leading word of each embedded list.
struct WCollider {
    unsigned field_0;
    unsigned field_4;
    unsigned field_8;
    unsigned field_c;
    unsigned field_10;
    unsigned field_14;
    unsigned field_18;
    unsigned field_1c;
    unsigned field_20;
    unsigned field_24;
    unsigned field_28;
    unsigned field_2c;
    unsigned field_30;
    unsigned field_34;
    unsigned field_38;
    unsigned char pad_3c[0x4];
    unsigned field_40;
    unsigned field_44;
    unsigned field_48;
    unsigned char pad_4c[0xc];
    unsigned field_58;
    unsigned char pad_5c[0x4];
    unsigned field_60;
    unsigned field_64;
    unsigned field_68;
    unsigned field_6c;
    unsigned char pad_70[0x4];
    unsigned field_74;
    unsigned field_78;
    unsigned field_7c;
    unsigned char field_80;
    unsigned char pad_81[0x3];
    unsigned field_84;
    unsigned field_88;
    union { unsigned field_8c; unsigned references; };
    unsigned field_90;
    unsigned field_94;

    static WCollider* NFS_THISCALL Construct(void* self, void* owner, void* wanted, void* tag);
    int IsEmpty() const;
    static void NFS_THISCALL Refresh(void* self, const unsigned* position,
                                    unsigned radius, unsigned char full);

    // 76C620/76C660: kept bit10 and conditional bitsC from sampled wanted.
    // Point margin is a raw original S+8 payload, never read as a C++ float.
    static unsigned NFS_THISCALL SelectFlagsForSegment(void* self, const float* ends);
    static unsigned NFS_THISCALL SelectFlagsForPoint(void* self, const float* point,
                                                   unsigned marginBits);

    // 772300: append to the shared collider registry, retaining this across
    // growth callbacks; full receiver result, no stack words.
    static WCollider* NFS_THISCALL RegisterInWorld(void* self);
    static void NFS_THISCALL UnregisterFromWorld(WCollider* collider);

    void Clear();
    void __attribute__((force_align_arg_pointer)) ClearSelectedLists(unsigned char flags);
    static void ClearAll();
    void Release();
    static void NFS_THISCALL Destroy(void* self);
    // Scalar delete: destroy, optionally free 0x98 bytes, return original self.
    static void* NFS_THISCALL Delete(void* self, unsigned flags);

private:
    void __attribute__((force_align_arg_pointer)) ClearPrimaryCollisionLists();
    void __attribute__((force_align_arg_pointer)) ClearSecondaryCollisionList();
    void __attribute__((force_align_arg_pointer)) ClearTrailingCollisionList();

    struct Construction;
    struct RefreshOperation;
    struct Destruction;
    struct FlagSelection;
    struct WorldRegistration;
    friend struct ColliderLifetimeEntries;
    void ReleaseWithIterator(void*& iterator);
};
static_assert(offsetof(WCollider, field_0) == 0x0);
static_assert(offsetof(WCollider, field_4) == 0x4);
static_assert(offsetof(WCollider, field_8) == 0x8);
static_assert(offsetof(WCollider, field_c) == 0xc);
static_assert(offsetof(WCollider, field_10) == 0x10);
static_assert(offsetof(WCollider, field_14) == 0x14);
static_assert(offsetof(WCollider, field_18) == 0x18);
static_assert(offsetof(WCollider, field_1c) == 0x1c);
static_assert(offsetof(WCollider, field_20) == 0x20);
static_assert(offsetof(WCollider, field_24) == 0x24);
static_assert(offsetof(WCollider, field_28) == 0x28);
static_assert(offsetof(WCollider, field_2c) == 0x2c);
static_assert(offsetof(WCollider, field_30) == 0x30);
static_assert(offsetof(WCollider, field_34) == 0x34);
static_assert(offsetof(WCollider, field_38) == 0x38);
static_assert(offsetof(WCollider, pad_3c) == 0x3c);
static_assert(offsetof(WCollider, pad_4c) == 0x4c);
static_assert(offsetof(WCollider, pad_5c) == 0x5c);
static_assert(offsetof(WCollider, pad_70) == 0x70);
static_assert(offsetof(WCollider, field_40) == 0x40);
static_assert(offsetof(WCollider, field_44) == 0x44);
static_assert(offsetof(WCollider, field_48) == 0x48);
static_assert(offsetof(WCollider, field_58) == 0x58);
static_assert(offsetof(WCollider, field_60) == 0x60);
static_assert(offsetof(WCollider, field_64) == 0x64);
static_assert(offsetof(WCollider, field_68) == 0x68);
static_assert(offsetof(WCollider, field_6c) == 0x6c);
static_assert(offsetof(WCollider, field_74) == 0x74);
static_assert(offsetof(WCollider, field_78) == 0x78);
static_assert(offsetof(WCollider, field_7c) == 0x7c);
static_assert(offsetof(WCollider, field_80) == 0x80);
static_assert(offsetof(WCollider, field_84) == 0x84);
static_assert(offsetof(WCollider, field_88) == 0x88);
static_assert(offsetof(WCollider, field_8c) == 0x8c);
static_assert(offsetof(WCollider, field_90) == 0x90);
static_assert(offsetof(WCollider, field_94) == 0x94);

}  // namespace nfs::world

#endif
