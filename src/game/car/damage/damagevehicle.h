#pragma once
#if defined(__x86_64__)
#include "game/car/damage/native_damage.h"
#else

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

struct DamageBehaviorOwner;

// 68CBB0 reads this denominator at +5C, both before and after callbacks.
struct DamageShockParameters {
    unsigned char unk_00[0x5c];
    volatile float forceDivisor;
};
static_assert(offsetof(DamageShockParameters, forceDivisor) == 0x5c);

// DamageVehicle, as its methods read it. The constructor 0x006B9920 sets
// the tables at +0x00, +0x08, +0x4C, +0x54, +0x58 and +0x60; a method
// reached through the table at +N is entered with `this` at +N. The size
// is the FastMem_Alloc operand of the factory 0x006BACC0. Offsets written
// with two types stay At<> in the bodies and are not fields here.
struct DamageVehicle {
    union { unsigned field_0; volatile unsigned primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; volatile unsigned interfaceTable08; };
    unsigned char pad_c[0x28];
    union { void* field_34; DamageBehaviorOwner* volatile behaviorOwner; };
    unsigned char pad_38[0x14];
    union { unsigned field_4c; volatile unsigned damageListenerTable; };
    union { void* field_50; void* volatile damageListenerRegistry; };
    union { unsigned field_54; volatile unsigned collisionListenerTable; };
    union { unsigned field_58; volatile unsigned eventListenerTable; };
    union { void* field_5c; void* volatile eventListenerRegistry; };
    union { unsigned field_60; volatile unsigned sequencerListenerTable; };
    union { void* field_64; void* volatile sequencerListenerRegistry; };
    unsigned field_68;
    unsigned char pad_6c[0xc];
    union { void* field_78; DamageShockParameters* volatile shockParameters; };
    unsigned char pad_7c[0xc];
    union { unsigned field_88; volatile float totaledDamage; };
    union { void* field_8c; void* volatile boundInterface4039C0; };
    union { void* field_90; void* volatile boundInterface4039F0; };
    union { void* field_94; void* volatile boundInterface404FF0; };
    union { unsigned field_98; volatile unsigned zoneDamage; };
    union { unsigned field_9c; volatile unsigned collisionPointXBits; };
    union { unsigned field_a0; volatile unsigned collisionPointYBits; };
    union { unsigned field_a4; volatile unsigned collisionPointZBits; };
    unsigned char pad_a8[0x4];
    union { void* field_ac; void* volatile pendingDamageHead; };
    unsigned field_b0;
    union { unsigned field_b4; volatile unsigned lightDamageMask; };

    static void* NFS_THISCALL ConstructEntry(void* self, void* source, void* scratch);
    static void NFS_THISCALL DestroyEntry(void* self);
    static void* CreateIncoming(volatile unsigned* originalWord);
    static void* CreateEntry(void** source);
    static void* DeleteIncoming(void* self, const volatile unsigned char* flags);
    static void* NFS_THISCALL DeleteEntry(void* self, unsigned flags);
    static void* NFS_THISCALL DeleteFrom08(void* self, unsigned flags);
    static void* NFS_THISCALL DeleteFrom4C(void* self, unsigned flags);
    static void* NFS_THISCALL DeleteFrom58(void* self, unsigned flags);
    static void* NFS_THISCALL DeleteFrom60(void* self, unsigned flags);

    // Impact receives the complete owner and reuses all six native argument homes.
    // The unsigned reply is the physical EAX transport of the native void path.
    static unsigned NFS_THISCALL OnImpactEntry(DamageVehicle*, unsigned, unsigned,
        unsigned, unsigned, unsigned, void*) __attribute__((naked, noipa));

    // The native listener receiver is the interface at owner +0x4C.
    static void ResetDamageComponents(DamageVehicle* vehicle)
        __attribute__((force_align_arg_pointer));
    static void NFS_THISCALL ResetDamageEntry(void* listener)
        __attribute__((force_align_arg_pointer));

    // Listener +0x3C is complete owner +0x88; native ordered x87 compare.
    unsigned IsTotaled() const volatile __attribute__((noipa));
    static unsigned NFS_THISCALL IsTotaledEntry(const void* listener)
        __attribute__((noipa, force_align_arg_pointer));

    unsigned DamageLight(unsigned mask, unsigned char set);
    static unsigned NFS_THISCALL DamageLightEntry(void*, unsigned, unsigned)
        __attribute__((naked, noipa));
    unsigned SetShockForce(float force, unsigned incomingReply = 0u);
    static unsigned NFS_THISCALL SetShockForceEntry(void*, unsigned)
        __attribute__((naked, noipa));

    unsigned OnCollision(void* event);
    static unsigned NFS_THISCALL OnCollisionEntry(void*, void*)
        __attribute__((naked, noipa));

    unsigned IsLightDamaged(unsigned mask) const;
    static unsigned NFS_THISCALL IsLightDamagedEntry(const void*, unsigned)
        __attribute__((naked, noipa));
    unsigned* GetZoneDamage(unsigned* output) const;
    static unsigned* NFS_THISCALL GetZoneDamageEntry(const void*, unsigned*)
        __attribute__((naked, noipa));
    // The native gate changes AL only and otherwise ignores its receiver.
    static unsigned CanDamageVisuals(unsigned incomingReply = 0u) __attribute__((noipa));
    static unsigned NFS_THISCALL CanDamageVisualsEntry(const void*)
        __attribute__((naked, noipa));

    unsigned WriteDynamicState(void* destination) const;
    // The sequencer face is owner +0x60; preserve actual scratch and S8.
    static unsigned NFS_THISCALL WriteDynamicStateEntry(const void*, unsigned, void*)
        __attribute__((naked, noipa));

    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void* self, const void* message);

private:
    static unsigned DamageLightIncoming(DamageVehicle*, const volatile unsigned*,
                                         const volatile unsigned char*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned ShockForceIncoming(void*, const volatile float&, unsigned)
        __attribute__((noipa, force_align_arg_pointer));
    struct CollisionFrame;
    struct Collision;
    static unsigned OnCollisionIncoming(DamageVehicle*, CollisionFrame*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    struct Impact;
    static unsigned OnImpactIncoming(DamageVehicle*, volatile unsigned*, unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned IsLightDamagedIncoming(const DamageVehicle*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned* GetZoneDamageIncoming(const DamageVehicle*, unsigned* const volatile*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned WriteDynamicStateIncoming(const DamageVehicle*, volatile unsigned*,
                                              const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    friend struct DamageRacer;
    void RefreshDamageInterfaces();
    void RefreshEventInterface();
    void* ResolveBehaviorInterface(unsigned selector);
    struct Lifetime;
    struct Construction;
    struct Destruction;
    struct Creation;
    void InstallInterfaceTables();
    void InitializeDamageData(void* heldHandle);
    void ResolveOwnerInterfaces(void* heldRegistry);
};

static_assert(offsetof(DamageVehicle, field_0) == 0x0);
static_assert(offsetof(DamageVehicle, field_8) == 0x8);
static_assert(offsetof(DamageVehicle, field_34) == 0x34);
static_assert(offsetof(DamageVehicle, field_4c) == 0x4c);
static_assert(offsetof(DamageVehicle, field_50) == 0x50);
static_assert(offsetof(DamageVehicle, field_54) == 0x54);
static_assert(offsetof(DamageVehicle, field_58) == 0x58);
static_assert(offsetof(DamageVehicle, field_5c) == 0x5c);
static_assert(offsetof(DamageVehicle, field_60) == 0x60);
static_assert(offsetof(DamageVehicle, field_64) == 0x64);
static_assert(offsetof(DamageVehicle, field_68) == 0x68);
static_assert(offsetof(DamageVehicle, field_78) == 0x78);
static_assert(offsetof(DamageVehicle, shockParameters) == 0x78);
static_assert(offsetof(DamageVehicle, field_88) == 0x88);
static_assert(offsetof(DamageVehicle, totaledDamage) == 0x88);
static_assert(offsetof(DamageVehicle, field_8c) == 0x8c);
static_assert(offsetof(DamageVehicle, field_90) == 0x90);
static_assert(offsetof(DamageVehicle, field_94) == 0x94);
static_assert(offsetof(DamageVehicle, field_98) == 0x98);
static_assert(offsetof(DamageVehicle, zoneDamage) == 0x98);
static_assert(offsetof(DamageVehicle, field_9c) == 0x9c);
static_assert(offsetof(DamageVehicle, collisionPointXBits) == 0x9c);
static_assert(offsetof(DamageVehicle, field_a0) == 0xa0);
static_assert(offsetof(DamageVehicle, collisionPointYBits) == 0xa0);
static_assert(offsetof(DamageVehicle, field_a4) == 0xa4);
static_assert(offsetof(DamageVehicle, collisionPointZBits) == 0xa4);
static_assert(offsetof(DamageVehicle, field_ac) == 0xac);
static_assert(offsetof(DamageVehicle, field_b0) == 0xb0);
static_assert(offsetof(DamageVehicle, field_b4) == 0xb4);
static_assert(offsetof(DamageVehicle, lightDamageMask) == 0xb4);
static_assert(sizeof(DamageVehicle) == 0xb8);

}  // namespace nfs::car
#endif
