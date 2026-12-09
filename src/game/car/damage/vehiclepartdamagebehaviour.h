#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::car {

// Complete D0-byte part-damage owner, allocated by CarRenderInfo at76041B.
// Construction75F0A0 owns 23 part cells +34..8C and ten zone cells +0C..30.
// Existing offset names remain available to the other proven methods.
struct __attribute__((may_alias)) VehiclePartDamageBehaviour {
    union { unsigned field_0; volatile unsigned primaryTable; };
    union { void* field_4; void* volatile owner; };
    union { unsigned field_8; volatile unsigned zoneCount; };
    union { void* field_c; void* volatile firstZone; };
    unsigned char pad_10[0x24];
    union { void* field_34; void* volatile firstPartRecord; };
    unsigned char pad_38[0x24];
    void* field_5c;
    unsigned char pad_60[0x10];
    void* field_70;
    short* field_74;
    unsigned char pad_78[0x18];
    float field_90;
    float field_94;
    float field_98;
    unsigned char pad_9c[0x4];
    unsigned field_a0;
    float field_a4;
    float field_a8;
    unsigned char pad_ac[0x4];
    float field_b0;
    float field_b4;
    float field_b8;
    unsigned char pad_bc[4];
    union { volatile unsigned field_c0; volatile float rotationVelocity; };
    union { volatile unsigned field_c4; volatile float rotationTravel; };
    unsigned char pad_c8[8];

    static VehiclePartDamageBehaviour* NFS_THISCALL ConstructEntry(
        VehiclePartDamageBehaviour*, void*) __attribute__((naked, noipa));
    unsigned Destroy() __attribute__((noipa));
    static unsigned NFS_THISCALL DestroyEntry(VehiclePartDamageBehaviour*)
        __attribute__((naked, noipa));
    static VehiclePartDamageBehaviour* NFS_THISCALL DeleteEntry(
        VehiclePartDamageBehaviour*, unsigned) __attribute__((naked, noipa));
    unsigned Reset() __attribute__((noipa));
    static unsigned NFS_THISCALL ResetEntry(VehiclePartDamageBehaviour*)
        __attribute__((noipa, force_align_arg_pointer));
    unsigned InitializePivots() __attribute__((noipa));
    static unsigned NFS_THISCALL InitializePivotsEntry(VehiclePartDamageBehaviour*)
        __attribute__((noipa, force_align_arg_pointer));

    // Pose73E5E0 traverses 23 pointer cells at +34..8C. Each is read after
    // the preceding copy callback, while the input matrix stays held.
    unsigned Pose(const void* matrix) __attribute__((noipa));
    static unsigned NFS_THISCALL PoseEntry(VehiclePartDamageBehaviour*, const void*)
        __attribute__((noipa, force_align_arg_pointer));

    // Glass stamping and part visibility retain the physical native EAX.
    unsigned ManageGlassDamage() __attribute__((noipa));
    static unsigned NFS_THISCALL ManageGlassDamageEntry(VehiclePartDamageBehaviour*)
        __attribute__((noipa, force_align_arg_pointer));
    unsigned HidePart(unsigned index) __attribute__((noipa));
    static unsigned NFS_THISCALL HidePartEntry(VehiclePartDamageBehaviour*, unsigned)
        __attribute__((noipa, force_align_arg_pointer));


    unsigned ApplyPackedZoneDamage(const unsigned* packed);
    static unsigned NFS_THISCALL ApplyPackedZoneDamageEntry(VehiclePartDamageBehaviour*, const unsigned*)
        __attribute__((naked, noipa));
    unsigned TickDamagePreview() __attribute__((noipa));
    static unsigned NFS_THISCALL TickDamagePreviewEntry(VehiclePartDamageBehaviour*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL RefreshDamageModelsEntry(VehiclePartDamageBehaviour*)
        __attribute__((noipa, force_align_arg_pointer));

    long double CalcPartRotation(const void* matrix, float limit,
                                 float stiffness, float damping, float scale);
    unsigned Update(const void* matrix);
    static long double NFS_THISCALL CalcPartRotationEntry(
        VehiclePartDamageBehaviour*, const void*, float, float, float, float)
        __attribute__((naked, noipa));
    static unsigned NFS_THISCALL UpdateEntry(VehiclePartDamageBehaviour*, const void*)
        __attribute__((naked, noipa));


    unsigned AnimatePart(unsigned, const float*, const void*) __attribute__((noipa));
    static unsigned NFS_THISCALL AnimatePartEntry(VehiclePartDamageBehaviour*, unsigned,
                                                  const float*, const void*)
        __attribute__((naked, noipa));


    unsigned SetZoneDamage(unsigned index, int level);
    static unsigned NFS_THISCALL SetZoneDamageEntry(VehiclePartDamageBehaviour*, unsigned, int)
        __attribute__((naked, noipa));

private:
    struct Construction;
    struct Destruction;
    static VehiclePartDamageBehaviour* ConstructIncoming(
        VehiclePartDamageBehaviour*, volatile unsigned&, volatile unsigned&, volatile unsigned&)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned DestroyIncoming(VehiclePartDamageBehaviour*, volatile unsigned&)
        __attribute__((noipa, force_align_arg_pointer));
    static VehiclePartDamageBehaviour* DeleteIncoming(
        VehiclePartDamageBehaviour*, const volatile unsigned char*)
        __attribute__((noipa, force_align_arg_pointer));
    unsigned RefreshDamageModels() __attribute__((noipa));
    static unsigned ApplyPackedZoneDamageIncoming(VehiclePartDamageBehaviour*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));

    struct RotationFrame;
    struct RotationReply { unsigned eax; unsigned travelBits; };
    RotationReply CalculateRotation(const void*, unsigned, unsigned, unsigned, unsigned)
        __attribute__((noipa));
    static unsigned CalculateRotationIncoming(VehiclePartDamageBehaviour*, RotationFrame*,
                                              const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned UpdateIncoming(VehiclePartDamageBehaviour*, const void*, volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));

    static unsigned AnimatePartIncoming(VehiclePartDamageBehaviour*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));

    static unsigned SetZoneDamageIncoming(VehiclePartDamageBehaviour*, const volatile unsigned*)
        __attribute__((noipa, force_align_arg_pointer));
};
static_assert(sizeof(VehiclePartDamageBehaviour) == 0xd0);
static_assert(offsetof(VehiclePartDamageBehaviour, field_c0) == 0xc0);
static_assert(offsetof(VehiclePartDamageBehaviour, field_c4) == 0xc4);
static_assert(offsetof(VehiclePartDamageBehaviour, field_0) == 0x0);
static_assert(offsetof(VehiclePartDamageBehaviour, field_4) == 0x4);
static_assert(offsetof(VehiclePartDamageBehaviour, field_8) == 0x8);
static_assert(offsetof(VehiclePartDamageBehaviour, field_c) == 0xc);
static_assert(offsetof(VehiclePartDamageBehaviour, field_34) == 0x34);
static_assert(offsetof(VehiclePartDamageBehaviour, firstPartRecord) == 0x34);
static_assert(offsetof(VehiclePartDamageBehaviour, field_74) == 0x74);
static_assert(offsetof(VehiclePartDamageBehaviour, field_90) == 0x90);
static_assert(offsetof(VehiclePartDamageBehaviour, field_94) == 0x94);
static_assert(offsetof(VehiclePartDamageBehaviour, field_98) == 0x98);
static_assert(offsetof(VehiclePartDamageBehaviour, field_a0) == 0xa0);
static_assert(offsetof(VehiclePartDamageBehaviour, field_a4) == 0xa4);
static_assert(offsetof(VehiclePartDamageBehaviour, field_a8) == 0xa8);
static_assert(offsetof(VehiclePartDamageBehaviour, field_b0) == 0xb0);
static_assert(offsetof(VehiclePartDamageBehaviour, field_b4) == 0xb4);
static_assert(offsetof(VehiclePartDamageBehaviour, field_b8) == 0xb8);
static_assert(offsetof(VehiclePartDamageBehaviour, field_5c) == 0x5c);
static_assert(offsetof(VehiclePartDamageBehaviour, field_70) == 0x70);

static_assert(offsetof(VehiclePartDamageBehaviour, rotationVelocity) == 0xc0);
static_assert(offsetof(VehiclePartDamageBehaviour, rotationTravel) == 0xc4);

}  // namespace nfs::car
