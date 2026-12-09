#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/car/suspension/chassis_state_values.h"

namespace nfs::car {

union SuspensionStepArgument;
struct SuspensionStepContext;
struct SuspensionForceContext;
struct SuspensionSteeringArguments;
struct ChassisState;
struct SplineWheelResetContext;

// SuspensionSpline, as its methods read it. The constructor 0x006B30C0
// sets the tables at +0x00, +0x08, +0x4C and +0x90. The size is the
// FastMem_Alloc operand of the factory 0x006B6C90. Offsets written with
// two types retain their raw aliases; the construction resource view names
// only the observed collections, registry link and state words.
// Further offsets are from the body at 0x00690EA0.
struct SuspensionConstructionSource;

#if defined(__i386__)
struct SuspensionSpline {
    static unsigned NFS_THISCALL WheelCount(void* wheelInterface);
    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void*);
    SuspensionSpline* Construct(SuspensionConstructionSource*);
    static void* NFS_THISCALL ConstructEntry(void*, void** source, void*);
    static void* CreateIncoming(volatile unsigned*);
    static void* CreateEntry(void**);
    void CreateWheels(void* context, void (*allocationChanged)(void*, void*, bool));
    void ResetWheelPlacement();
    static void NFS_THISCALL ResetWheelPlacementEntry(void*);

    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x28];
    union { void* field_34; void* volatile resetOwner; };
    unsigned char pad_38[0xc];
    int field_44;
    unsigned char pad_48[0x4];
    unsigned field_4c;
    unsigned char pad_50[0x40];
    unsigned field_90;
    void* field_94;
    unsigned char pad_98[0x8];
    unsigned char* field_a0;
    unsigned char pad_a4[0x30];
    union { void* field_d4; void* volatile boundInterfaceD4; };
    union { void* field_d8; void* volatile boundInterfaceD8; };
    union { void* field_dc; void* volatile boundInterfaceDC; };
    union { void* field_e0; void* volatile boundInterfaceE0; };
    union { unsigned char pad_e4[4]; volatile unsigned groundedWheelCount; };
    float field_e8;
    union {
        unsigned char pad_ec[0x10];
        struct { unsigned char unk_ec[0xc]; volatile unsigned resetMarker; };
    };
    int field_fc;
    unsigned char field_100;
    unsigned char field_101;
    unsigned char pad_102[0x2];
    float field_104;
    unsigned char pad_108[0x40];
    float field_148;
    float field_14c;
    float field_150;
    float field_154;
    float field_158;
    float field_15c;
    float field_160;
    float field_164;
    float field_168;
    float field_16c;
    float field_170;
    float field_174;
    float field_178;
    float field_17c;
    void* field_180;
    void* field_184;
    void* field_188;
    void* field_18c;

    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);

    void BuildSteeringDirections(SuspensionSteeringArguments& arguments);
    static void NFS_THISCALL BuildSteeringDirectionsEntry(void*, void*, float*, float*);

    void SolveWheelForces(ChassisState& state);
    static void NFS_THISCALL SolveWheelForcesEntry(void*, void*);

    void SimulateStep(SuspensionStepArgument& step);
    static void NFS_THISCALL SimulateStepEntry(void*, float);

private:
    void ResetPlacedWheel(SplineWheelResetContext&, unsigned);
    static void* DeleteIncoming(SuspensionSpline*, const volatile unsigned char* originalFlags);
    void PrepareWheelForces(SuspensionForceContext& context);
    void SolveWheelContact(SuspensionForceContext& context, unsigned index);
    void ResolveWheelForces(SuspensionForceContext& context);
    void ResetStepWheel(unsigned index);
    void ResetStepWheels();
    void ConfigureStepControls();
    void AdvanceStepTimer(SuspensionStepArgument& step);
    void ApplyStepAerodynamics(SuspensionStepContext& context);
};

static_assert(offsetof(SuspensionSpline, field_0) == 0x0);
static_assert(offsetof(SuspensionSpline, field_8) == 0x8);
static_assert(offsetof(SuspensionSpline, field_34) == 0x34);
static_assert(offsetof(SuspensionSpline, field_44) == 0x44);
static_assert(offsetof(SuspensionSpline, field_4c) == 0x4c);
static_assert(offsetof(SuspensionSpline, field_90) == 0x90);
static_assert(offsetof(SuspensionSpline, field_94) == 0x94);
static_assert(offsetof(SuspensionSpline, field_a0) == 0xa0);
static_assert(offsetof(SuspensionSpline, field_d4) == 0xd4);
static_assert(offsetof(SuspensionSpline, field_d8) == 0xd8);
static_assert(offsetof(SuspensionSpline, field_dc) == 0xdc);
static_assert(offsetof(SuspensionSpline, field_e0) == 0xe0);
static_assert(offsetof(SuspensionSpline, field_e8) == 0xe8);
static_assert(offsetof(SuspensionSpline, field_fc) == 0xfc);
static_assert(offsetof(SuspensionSpline, field_100) == 0x100);
static_assert(offsetof(SuspensionSpline, field_101) == 0x101);
static_assert(offsetof(SuspensionSpline, field_104) == 0x104);
static_assert(offsetof(SuspensionSpline, field_148) == 0x148);
static_assert(offsetof(SuspensionSpline, field_14c) == 0x14c);
static_assert(offsetof(SuspensionSpline, field_150) == 0x150);
static_assert(offsetof(SuspensionSpline, field_154) == 0x154);
static_assert(offsetof(SuspensionSpline, field_158) == 0x158);
static_assert(offsetof(SuspensionSpline, field_15c) == 0x15c);
static_assert(offsetof(SuspensionSpline, field_160) == 0x160);
static_assert(offsetof(SuspensionSpline, field_164) == 0x164);
static_assert(offsetof(SuspensionSpline, field_168) == 0x168);
static_assert(offsetof(SuspensionSpline, field_16c) == 0x16c);
static_assert(offsetof(SuspensionSpline, field_170) == 0x170);
static_assert(offsetof(SuspensionSpline, field_174) == 0x174);
static_assert(offsetof(SuspensionSpline, field_178) == 0x178);
static_assert(offsetof(SuspensionSpline, field_17c) == 0x17c);
static_assert(offsetof(SuspensionSpline, field_180) == 0x180);
static_assert(offsetof(SuspensionSpline, field_184) == 0x184);
static_assert(offsetof(SuspensionSpline, field_188) == 0x188);
static_assert(offsetof(SuspensionSpline, field_18c) == 0x18c);
static_assert(offsetof(SuspensionSpline, resetOwner) == 0x34);
static_assert(offsetof(SuspensionSpline, groundedWheelCount) == 0xe4);
static_assert(offsetof(SuspensionSpline, resetMarker) == 0xf8);
static_assert(sizeof(SuspensionSpline) == 0x190);

static_assert(offsetof(SuspensionSpline, boundInterfaceD4) == 0xd4);
static_assert(offsetof(SuspensionSpline, boundInterfaceD8) == 0xd8);
static_assert(offsetof(SuspensionSpline, boundInterfaceDC) == 0xdc);
static_assert(offsetof(SuspensionSpline, boundInterfaceE0) == 0xe0);

#else
struct SplineWheelForceState;
struct SuspensionSpline {
    SplineWheelForceState* forces;
    ChassisStateScalar steeringBound,currentTurn,previousTurn,previousWeight;
    void BuildSteeringDirections(SuspensionSteeringArguments&);
    static void NFS_THISCALL BuildSteeringDirectionsEntry(void*,void*,float*,float*);
    void SolveWheelForces(ChassisState&);
    static void NFS_THISCALL SolveWheelForcesEntry(void*,void*);
private:
    void PrepareWheelForces(SuspensionForceContext&);
    void SolveWheelContact(SuspensionForceContext&,unsigned);
    void ResolveWheelForces(SuspensionForceContext&);
};
#endif

}  // namespace nfs::car
