#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// SimpleChopper, as its methods read it, from the object base.
// Every offset is proven by a body that reads or writes it; a word read
// under two types stays At<> in the bodies and is not a field here.
// The constructor 0x006B41D0 stores the vtables at +0x0, +0x8, +0x4C;
// a method that is a slot of a later table gets `this` that far above
// the base.
// Construction and the allocation factory prove the complete 0xD4 extent.
struct ChopperConstructionSource;

struct SimpleChopper {
    SimpleChopper* Construct(ChopperConstructionSource* source);
    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void* message);

    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);
    static void* NFS_THISCALL ConstructEntry(void*, void* source, void*);
    static void* CreateIncoming(volatile unsigned* originalWord);
    static void* CreateEntry(void** source);

    unsigned char pad_0[0x34];
    union { void* field_34; void* volatile behaviorOwner; };
    unsigned char pad_38[0xc];
    void* field_44;
    unsigned char pad_48[0x8];
    void* field_50;
    unsigned char pad_54[0x18];
    void* field_6c;
    void* field_70;
    void* field_74;
    float desiredVelocity[3];
    unsigned char pad_84[0xc];
    float desiredFacing[3];
    unsigned char pad_9c[0x8];
    void* field_a4;
    unsigned char pad_a8[0x1c];
    unsigned char field_c4;
    unsigned char pad_c5[0x3];
    union { void* field_c8; void* volatile binding4039f0; };
    union { void* field_cc; void* volatile binding4039c0; };
    union { void* field_d0; void* volatile binding405000; };
private:
    static void RefreshBehaviorBindingsOwned(SimpleChopper*, const void* heldMessage);
    void RefreshPrimaryBindings();
    static void* DeleteIncoming(SimpleChopper*, const volatile unsigned char* originalFlags);
};
static_assert(offsetof(SimpleChopper, field_34) == 0x34);
static_assert(offsetof(SimpleChopper, behaviorOwner) == 0x34);
static_assert(offsetof(SimpleChopper, field_44) == 0x44);
static_assert(offsetof(SimpleChopper, field_50) == 0x50);
static_assert(offsetof(SimpleChopper, field_6c) == 0x6c);
static_assert(offsetof(SimpleChopper, field_70) == 0x70);
static_assert(offsetof(SimpleChopper, field_74) == 0x74);
static_assert(offsetof(SimpleChopper, desiredVelocity) == 0x78);
static_assert(offsetof(SimpleChopper, desiredFacing) == 0x90);
static_assert(offsetof(SimpleChopper, field_a4) == 0xa4);
static_assert(offsetof(SimpleChopper, field_c4) == 0xc4);
static_assert(offsetof(SimpleChopper, field_c8) == 0xc8);
static_assert(offsetof(SimpleChopper, field_cc) == 0xcc);
static_assert(offsetof(SimpleChopper, field_d0) == 0xd0);

static_assert(offsetof(SimpleChopper, binding4039f0) == 0xc8);
static_assert(offsetof(SimpleChopper, binding4039c0) == 0xcc);
static_assert(offsetof(SimpleChopper, binding405000) == 0xd0);
static_assert(sizeof(SimpleChopper) == 0xd4);

}  // namespace nfs::car
