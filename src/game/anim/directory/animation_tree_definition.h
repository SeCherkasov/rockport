#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/anim/legacy/animkeyedlink.h"

namespace nfs::anim {
// Observed prefix of the keyed tree definition, not an allocation-size claim.
// Construct44E000 writes a further sixteen DWORDs starting at +18.
struct AnimationTreeDefinition {
    union { const AnimKeyedLinkVtablePrefix* field_0; const AnimKeyedLinkVtablePrefix* table; };
    unsigned char pad_4[8];
    union { void* field_c; void* key; };
    unsigned char pad_10[8];
    unsigned field_18;
    static AnimationTreeDefinition* NFS_THISCALL ConstructEntry(
        AnimationTreeDefinition*, void*, void*, const unsigned*)
        __attribute__((naked, noipa));
    static AnimationTreeDefinition* Construct(
        AnimationTreeDefinition*, void*, void*, const unsigned*) __attribute__((noipa));
    static unsigned DrainRing(void* sentinel)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL DrainRingEntry(void*)
        __attribute__((naked, noipa));
    static unsigned Destroy(AnimationTreeDefinition*) __attribute__((noipa));
    static unsigned NFS_THISCALL DestroyEntry(AnimationTreeDefinition*)
        __attribute__((naked, noipa));
    static void* Delete(AnimationTreeDefinition*, unsigned) __attribute__((noipa));
    static void* NFS_THISCALL DeleteEntry(void*, unsigned)
        __attribute__((naked, noipa));
};
static_assert(offsetof(AnimationTreeDefinition, table) == 0);
static_assert(offsetof(AnimationTreeDefinition, key) == 0xc);
static_assert(offsetof(AnimationTreeDefinition, field_18) == 0x18);
static_assert(sizeof(AnimationTreeDefinition) == 0x1c);
}
