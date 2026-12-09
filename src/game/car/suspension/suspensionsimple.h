#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::car {
struct SuspensionConstructionSource;
struct SuspensionConstructionOwner;
union SimpleSuspensionStep;
union SimpleControlWord;
struct SimpleSteeringArguments;
union __attribute__((may_alias)) SimpleControlScalar {
    volatile float value;
    volatile unsigned bits;
};
struct ChassisState;

// SuspensionSimple, as its methods read it. The constructor 0x006B2630
// sets the tables at +0x00, +0x08, +0x4C, +0x90 and +0x94; OnCollision
// 0x0069F9C0 is reached through the table at +0x90 and is entered with
// `this` there. The size is the FastMem_Alloc operand of the factory
// 0x006B6B50. +0x48 is read by Simulate 0x006B2870. Offsets written with
// two types stay At<> in the bodies and are not fields here.
// Further fields are from the bodies at 0x006903C0, 0x0069F9C0.
struct __attribute__((may_alias)) SuspensionSimple {
    static unsigned NFS_THISCALL WheelCount(void* wheelInterface);
    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void*);
    SuspensionSimple* Construct(SuspensionConstructionSource*);
    static void* NFS_THISCALL ConstructEntry(void*, void** source, void* scratch);
    static void* CreateIncoming(volatile unsigned* originalWord);
    static void* CreateEntry(void** source);

    void Steer(SimpleSteeringArguments&);
    void DistributeDrive(SimpleControlWord&);
    void OnCollision(SimpleControlWord&);
    static void NFS_THISCALL SteerEntry(void*, void*, void*, void*);
    static void NFS_THISCALL DistributeDriveEntry(void*, void*);
    static void NFS_THISCALL OnCollisionEntry(void*, const void*);

    void SimulateStep(SimpleSuspensionStep&);
    static void NFS_THISCALL SimulateStepEntry(void*, float);

    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);
    static void* DeleteIncoming(SuspensionSimple*, const volatile unsigned char*);

    union { unsigned field_0; volatile unsigned primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; volatile unsigned secondaryTable; };
    unsigned char pad_c[0x28];
    union { void* field_34; SuspensionConstructionOwner* volatile owner; };
    unsigned char pad_38[0xc];
    int field_44;
    void* field_48;
    union { unsigned field_4c; volatile unsigned suspensionTable; };
    unsigned char pad_50[0x38];
    float field_88;
    union {
        unsigned char pad_8c[0x8];
        struct { unsigned char unk_8c[4]; volatile unsigned collisionListenerTable; };
    };
    union { unsigned field_94; volatile unsigned listenerTypeTable; };
    union {
        struct { unsigned char field_98; unsigned char pad_99[0x13]; };
        attrib::CollectionHandle unk_98Collection;
        attrib::CollectionHandle brakeAttributes;
    };
    union {
        struct {
            unsigned char field_ac;
            unsigned char pad_ad[0x7];
            union { void* field_b4; void* volatile steeringAttributes; };
            unsigned char pad_b8[0x8];
        };
        attrib::CollectionHandle unk_acCollection;
        attrib::CollectionHandle tireAttributes;
    };
    union {
        struct { unsigned char field_c0; unsigned char pad_c1[0x13]; };
        attrib::CollectionHandle unk_c0Collection;
        attrib::CollectionHandle suspensionAttributes;
    };
    union {
        struct {
            unsigned char field_d4;
            unsigned char pad_d5[0x7];
            union { void* field_dc; void* volatile driveAttributes; };
            unsigned char pad_e0[0x8];
        };
        attrib::CollectionHandle unk_d4Collection;
        attrib::CollectionHandle transmissionAttributes;
    };
    union { void* field_e8; void* volatile unkInterface_e8; void* volatile boundInterfaceE8; };
    union { void* field_ec; void* volatile unkInterface_ec; void* volatile boundInterfaceEC; };
    union { void* field_f0; void* volatile unkInterface_f0; void* volatile boundInterfaceF0; };
    union { void* field_f4; void* volatile unkInterface_f4; void* volatile boundInterfaceF4; };
    union { void* field_f8; void* volatile unkInterface_f8; void* volatile boundInterfaceF8; };
    float field_fc;
    float field_100;
    unsigned char field_104;
    unsigned char pad_105[0x3];
    union { int field_108; volatile unsigned steeringOuterWord; };
    union { int field_10c; volatile unsigned steeringInnerWord; };
    float field_110;
    union { unsigned char pad_114[0x4]; volatile unsigned unk_114; };
    union { float field_118; SimpleControlScalar collisionResponse; };
    union { float field_11c; SimpleControlScalar steeringDegrees; };
    int field_120;
    int field_124;
    unsigned char field_128;
    unsigned char pad_129[0x3];
    union {
        struct { void* field_12c; void* field_130; void* field_134; void* field_138; };
        void* volatile wheels[4];
    };
private:
    void PushDriveWheel(unsigned, const volatile float&, long double, unsigned char, bool);
    void BeginWheelFrame(ChassisState&);
    void ApplyStepAerodynamics(ChassisState&);
    void AdvanceStepTimers(ChassisState&, SimpleSuspensionStep&);
};

static_assert(offsetof(SuspensionSimple, field_0) == 0x0);
static_assert(offsetof(SuspensionSimple, field_8) == 0x8);
static_assert(offsetof(SuspensionSimple, field_34) == 0x34);
static_assert(offsetof(SuspensionSimple, field_44) == 0x44);
static_assert(offsetof(SuspensionSimple, field_48) == 0x48);
static_assert(offsetof(SuspensionSimple, field_4c) == 0x4c);
static_assert(offsetof(SuspensionSimple, field_88) == 0x88);
static_assert(offsetof(SuspensionSimple, field_94) == 0x94);
static_assert(offsetof(SuspensionSimple, field_98) == 0x98);
static_assert(offsetof(SuspensionSimple, field_ac) == 0xac);
static_assert(offsetof(SuspensionSimple, field_b4) == 0xb4);
static_assert(offsetof(SuspensionSimple, field_c0) == 0xc0);
static_assert(offsetof(SuspensionSimple, field_d4) == 0xd4);
static_assert(offsetof(SuspensionSimple, field_dc) == 0xdc);
static_assert(offsetof(SuspensionSimple, field_e8) == 0xe8);
static_assert(offsetof(SuspensionSimple, field_ec) == 0xec);
static_assert(offsetof(SuspensionSimple, field_f0) == 0xf0);
static_assert(offsetof(SuspensionSimple, field_f4) == 0xf4);
static_assert(offsetof(SuspensionSimple, field_f8) == 0xf8);
static_assert(offsetof(SuspensionSimple, field_fc) == 0xfc);
static_assert(offsetof(SuspensionSimple, field_100) == 0x100);
static_assert(offsetof(SuspensionSimple, field_104) == 0x104);
static_assert(offsetof(SuspensionSimple, field_108) == 0x108);
static_assert(offsetof(SuspensionSimple, field_10c) == 0x10c);
static_assert(offsetof(SuspensionSimple, field_110) == 0x110);
static_assert(offsetof(SuspensionSimple, field_118) == 0x118);
static_assert(offsetof(SuspensionSimple, field_11c) == 0x11c);
static_assert(offsetof(SuspensionSimple, field_120) == 0x120);
static_assert(offsetof(SuspensionSimple, field_124) == 0x124);
static_assert(offsetof(SuspensionSimple, field_128) == 0x128);
static_assert(offsetof(SuspensionSimple, field_12c) == 0x12c);
static_assert(offsetof(SuspensionSimple, field_130) == 0x130);
static_assert(offsetof(SuspensionSimple, field_134) == 0x134);
static_assert(offsetof(SuspensionSimple, field_138) == 0x138);

static_assert(offsetof(SuspensionSimple, collisionListenerTable) == 0x90);
static_assert(offsetof(SuspensionSimple, listenerTypeTable) == 0x94);
static_assert(offsetof(SuspensionSimple, unk_98Collection) == 0x98);
static_assert(offsetof(SuspensionSimple, unk_acCollection) == 0xac);
static_assert(offsetof(SuspensionSimple, unk_c0Collection) == 0xc0);
static_assert(offsetof(SuspensionSimple, unk_d4Collection) == 0xd4);
static_assert(offsetof(SuspensionSimple, wheels) == 0x12c);
static_assert(offsetof(SuspensionSimple, owner) == 0x34);
static_assert(offsetof(SuspensionSimple, brakeAttributes) == 0x98);
static_assert(offsetof(SuspensionSimple, tireAttributes) == 0xac);
static_assert(offsetof(SuspensionSimple, suspensionAttributes) == 0xc0);
static_assert(offsetof(SuspensionSimple, transmissionAttributes) == 0xd4);
static_assert(offsetof(SuspensionSimple, unk_114) == 0x114);
static_assert(offsetof(SuspensionSimple, steeringAttributes) == 0xb4);
static_assert(offsetof(SuspensionSimple, driveAttributes) == 0xdc);
static_assert(offsetof(SuspensionSimple, steeringOuterWord) == 0x108);
static_assert(offsetof(SuspensionSimple, steeringInnerWord) == 0x10c);
static_assert(offsetof(SuspensionSimple, collisionResponse) == 0x118);
static_assert(offsetof(SuspensionSimple, steeringDegrees) == 0x11c);
static_assert(sizeof(SimpleControlScalar) == 4);
static_assert(sizeof(SuspensionSimple) == 0x13c);

static_assert(offsetof(SuspensionSimple, boundInterfaceE8) == 0xe8);
static_assert(offsetof(SuspensionSimple, boundInterfaceEC) == 0xec);
static_assert(offsetof(SuspensionSimple, boundInterfaceF0) == 0xf0);
static_assert(offsetof(SuspensionSimple, boundInterfaceF4) == 0xf4);
static_assert(offsetof(SuspensionSimple, boundInterfaceF8) == 0xf8);

}  // namespace nfs::car
