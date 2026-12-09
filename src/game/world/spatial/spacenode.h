#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::math { struct Matrix4; }

namespace nfs::world {

// SpaceNode, as its methods read it. Offsets are from the bodies at
// 0x007477A0, 0x007477F0, 0x007513D0, 0x00756890; the size is not known.
struct SpaceNode {
    static SpaceNode* Create(void* parent) __attribute__((noipa));
    static SpaceNode* CreateEntry(void* parent) __attribute__((naked, noipa));
    static SpaceNode* NFS_THISCALL Initialize(SpaceNode*, void* parent) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL Destroy(SpaceNode*) __attribute__((force_align_arg_pointer));
    static SpaceNode* NFS_THISCALL DeletePooled(SpaceNode*, unsigned flags) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL SetParent(SpaceNode*, void* parent) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL DetachParent(SpaceNode*) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL DrainChildren(SpaceNode*) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL DetachChild(SpaceNode*, void* child) __attribute__((force_align_arg_pointer));

    static void NFS_THISCALL AppendChild(SpaceNode* entry, void* child) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ReleaseReference(SpaceNode* entry) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL MarkSubtreeDirty(SpaceNode* entry) __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL UpdateWorldPlacement(SpaceNode* entry) __attribute__((force_align_arg_pointer));
    static const math::Matrix4* NFS_THISCALL WorldPlacement(SpaceNode* entry)
        __attribute__((noipa, force_align_arg_pointer));
    static void ServiceDeferredDeletes() __attribute__((force_align_arg_pointer));

    unsigned char pad_0[0x10];
    void* field_10;
    void* field_14;
    unsigned char* field_18;
    unsigned char pad_1c[0x84];
    float field_a0;
    float field_a4;
    float field_a8;
    unsigned char pad_ac[0x4];
    float field_b0;
    float field_b4;
    float field_b8;
    unsigned char pad_bc[0x2c];
    unsigned field_e8;
    unsigned char pad_ec[0x4];
    void* field_f0;
    volatile unsigned worldPlacementDirty;
};
static_assert(offsetof(SpaceNode, field_10) == 0x10);
static_assert(offsetof(SpaceNode, field_14) == 0x14);
static_assert(offsetof(SpaceNode, field_18) == 0x18);
static_assert(offsetof(SpaceNode, field_a0) == 0xa0);
static_assert(offsetof(SpaceNode, field_a4) == 0xa4);
static_assert(offsetof(SpaceNode, field_a8) == 0xa8);
static_assert(offsetof(SpaceNode, field_b0) == 0xb0);
static_assert(offsetof(SpaceNode, field_b4) == 0xb4);
static_assert(offsetof(SpaceNode, field_b8) == 0xb8);
static_assert(offsetof(SpaceNode, field_e8) == 0xe8);
static_assert(offsetof(SpaceNode, field_f0) == 0xf0);
static_assert(offsetof(SpaceNode, worldPlacementDirty) == 0xf4);

}  // namespace nfs::world
