#pragma once
#if defined(__x86_64__)
#include "game/car/damage/native_damage.h"
#else

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// Borrowed DamageRacer layout through +0xD8, read by its damage methods
// and initialized by constructor6B9B20. Opaque providers remain borrowed.
struct __attribute__((may_alias)) DamageRacer {
    volatile unsigned primaryTable;
    unsigned char pad_4[4];
    volatile unsigned interfaceTable08;
    unsigned char pad_c[0x10];
    unsigned char field_1c;
    unsigned char field_1d;
    unsigned char field_1e;
    unsigned char field_1f;
    unsigned char pad_20[0x14];
    void* field_34;
    unsigned char pad_38[0x14];
    union { unsigned field_4c; volatile unsigned damageListenerTable; };
    unsigned char pad_50[4];
    volatile unsigned collisionListenerTable;
    volatile unsigned eventListenerTable;
    unsigned field_5c;
    volatile unsigned sequencerListenerTable;
    unsigned char pad_64[4];
    union { float field_68; volatile float normalizedCountdown; };
    unsigned char pad_6c[0xc];
    union { void* field_78; void* volatile countdownRateSource; };
    unsigned field_7c;
    unsigned field_80;
    unsigned field_84;
    unsigned field_88;
    unsigned char pad_8c[0xc];
    unsigned zoneDamage;
    unsigned char pad_9c[0x18];
    unsigned lightDamageMask;
    volatile unsigned tireInterfaceTable;
    void* volatile tireInterfaceRegistry;
    union { void* field_c0; void* volatile boundVehicleInterface; };
    union { float field_c4[4]; volatile float blowoutCountdowns[4]; volatile unsigned countdownWords[4]; };
    union { unsigned char field_d4[4]; volatile unsigned char blowoutStates[4]; unsigned char tireDamage[4]; volatile unsigned tireStatesWord; };

    // Native TC2/RET8; holds S8, then S4 before invoking the common base.
    static DamageRacer* NFS_THISCALL ConstructEntry(DamageRacer*, void*, void*)
        __attribute__((naked, noipa));

    unsigned Destroy();
    static unsigned NFS_THISCALL DestroyEntry(DamageRacer*)
        __attribute__((naked, noipa));
    static DamageRacer* NFS_THISCALL DeleteEntry(DamageRacer*, unsigned)
        __attribute__((naked, noipa));
    static DamageRacer* NFS_THISCALL DeleteFrom08(void*, unsigned)
        __attribute__((naked, noipa));
    static DamageRacer* NFS_THISCALL DeleteFrom4C(void*, unsigned)
        __attribute__((naked, noipa));
    static DamageRacer* NFS_THISCALL DeleteFrom58(void*, unsigned)
        __attribute__((naked, noipa));
    static DamageRacer* NFS_THISCALL DeleteFrom60(void*, unsigned)
        __attribute__((naked, noipa));
    static DamageRacer* NFS_THISCALL DeleteFromB8(void*, unsigned)
        __attribute__((naked, noipa));

    unsigned OnTaskSimulate(float elapsed);
    static unsigned SimulateIncoming(DamageRacer*, const volatile float&,
                                     volatile unsigned& allocationCell)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL OnTaskSimulateEntry(DamageRacer*, unsigned elapsedBits)
        __attribute__((naked, noipa));

    // The native damage listener is at owner +0x4C. Full reply is zero.
    unsigned ResetDamage() __attribute__((noipa));
    static unsigned NFS_THISCALL ResetDamageEntry(void* listener)
        __attribute__((noipa, force_align_arg_pointer));

    unsigned GetTireState(unsigned index) const __attribute__((noipa));
    static unsigned NFS_THISCALL GetTireStateEntry(void*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));

    // Published tire interface is owner +B8; the four states live at D4..D7.
    static unsigned NFS_THISCALL CountBlownTiresEntry(void*)
        __attribute__((naked, noipa));
    // Published light/damage faces are +58/+4C, both TC1/RET4.
    static unsigned NFS_THISCALL IsLightDamagedEntry(void*, unsigned)
        __attribute__((naked, noipa));
    static unsigned* NFS_THISCALL GetZoneDamageEntry(void*, unsigned*)
        __attribute__((naked, noipa));
    // This slot ignores self; its reply retains the physical pointer high bits.
    static unsigned NFS_THISCALL CanDamageVisualsEntry(DamageRacer*)
        __attribute__((noipa, force_align_arg_pointer));

    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void* self, const void* message);

private:
    struct Destruction;
    void InstallDestructionTables();
    static unsigned DestroyIncoming(DamageRacer*, volatile unsigned&)
        __attribute__((noipa, force_align_arg_pointer));
    static DamageRacer* DeleteIncoming(DamageRacer*, const volatile unsigned char*)
        __attribute__((noipa, force_align_arg_pointer));
    struct Construction;
    static DamageRacer* ConstructIncoming(DamageRacer*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static void SimulateProtected(void*);
    static unsigned CountBlownTires(const DamageRacer*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned IsLightDamagedIncoming(DamageRacer*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned* GetZoneDamageIncoming(DamageRacer*, unsigned* const volatile*)
        __attribute__((noipa, force_align_arg_pointer));
};

static_assert(offsetof(DamageRacer, primaryTable) == 0);
static_assert(offsetof(DamageRacer, interfaceTable08) == 8);
static_assert(offsetof(DamageRacer, damageListenerTable) == 0x4c);
static_assert(offsetof(DamageRacer, collisionListenerTable) == 0x54);
static_assert(offsetof(DamageRacer, eventListenerTable) == 0x58);
static_assert(offsetof(DamageRacer, sequencerListenerTable) == 0x60);
static_assert(offsetof(DamageRacer, tireInterfaceTable) == 0xb8);
static_assert(offsetof(DamageRacer, tireInterfaceRegistry) == 0xbc);
static_assert(offsetof(DamageRacer, countdownWords) == 0xc4);
static_assert(offsetof(DamageRacer, tireStatesWord) == 0xd4);
static_assert(offsetof(DamageRacer, field_1c) == 0x1c);
static_assert(offsetof(DamageRacer, field_1d) == 0x1d);
static_assert(offsetof(DamageRacer, field_1e) == 0x1e);
static_assert(offsetof(DamageRacer, field_1f) == 0x1f);
static_assert(offsetof(DamageRacer, field_34) == 0x34);
static_assert(offsetof(DamageRacer, field_4c) == 0x4c);
static_assert(offsetof(DamageRacer, field_5c) == 0x5c);
static_assert(offsetof(DamageRacer, field_68) == 0x68);
static_assert(offsetof(DamageRacer, field_78) == 0x78);
static_assert(offsetof(DamageRacer, field_7c) == 0x7c);
static_assert(offsetof(DamageRacer, field_80) == 0x80);
static_assert(offsetof(DamageRacer, field_84) == 0x84);
static_assert(offsetof(DamageRacer, field_88) == 0x88);
static_assert(offsetof(DamageRacer, zoneDamage) == 0x98);
static_assert(offsetof(DamageRacer, lightDamageMask) == 0xb4);
static_assert(offsetof(DamageRacer, tireDamage) == 0xd4);
static_assert(offsetof(DamageRacer, field_c0) == 0xc0);
static_assert(offsetof(DamageRacer, field_c4) == 0xc4);
static_assert(offsetof(DamageRacer, field_d4) == 0xd4);

}  // namespace nfs::car
#endif
