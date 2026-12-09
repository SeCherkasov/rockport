#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/math/calculation.h"
#if defined(__x86_64__)
#include "game/car/suspension/chassis_native_interfaces.h"
#endif

namespace nfs::car {

struct AerodynamicArguments;
struct AerodynamicContext;
struct CenterOfGravityArguments;
union ChassisRestArgument;
struct ChassisRestContext;
struct ChassisState;
struct ChassisStateArguments;
struct ChassisStateContext;

// 0x0068D420: one state pointer, RET 4, wide ST(0); ECX is unused.
// The state parameter word is read only; Ramp mutates its own low argument.
math::Calculation NFS_STDCALL ComputeMaxSlip_68d420(void* state);
using MaxSlipFn = decltype(ComputeMaxSlip_68d420);

// One state pointer on the stack, RET 4, unrounded ST(0) result. Neither
// body reads ECX; its incoming state word becomes the rounded Ramp key.
math::Calculation NFS_STDCALL ComputeLateralGripScale_68d5f0(void* state);
using LateralGripScaleFn = decltype(ComputeLateralGripScale_68d5f0);

// Chassis, as its methods read it. Offsets are from the bodies at 0x0068D6A0,
// 0x0068D800, 0x0068D8E0, 0x0069D4D0, 0x006A8F40, 0x006B1A20; the size is not
// known (no allocation site read).
struct __attribute__((may_alias)) Chassis {
    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void*);
    void* ResolveBehaviorInterface(unsigned selector);
    unsigned field_0;
    unsigned char pad_4[0x4];
    unsigned field_8;
    unsigned char pad_c[0x28];
    union { void* field_34; void* volatile behaviorOwner; };
    unsigned char pad_38[0x10];
    void* field_48;
    unsigned char field_4c;
    unsigned char pad_4d[0x7];
    union { void* field_54; void* volatile boundInterface54; };
    union { void* field_58; void* volatile boundInterface58; };
    union { void* field_5c; void* volatile boundInterface5C; };
    union { void* field_60; void* volatile boundInterface60; };
    union { void* field_64; void* volatile boundInterface64; };
    union { void* field_68; void* volatile boundInterface68; };
    union { void* field_6c; void* volatile boundInterface6C; };
    unsigned char pad_70[0x8];
    void* field_78;
#if defined(__x86_64__)
    void* nativeWheelList;
    ChassisAerodynamicGlobals* aerodynamicGlobals;
    volatile float tireHeatBlend;
#endif

    void UpdateTireHeat(const ChassisState& state);
    static void NFS_THISCALL UpdateTireHeatEntry(void*, const ChassisState*);

    void GatherState(ChassisStateArguments& arguments);
    static void NFS_THISCALL GatherStateEntry(void*, float, void*);

    int StabilizeAtRest(ChassisRestArgument& argument);
    static int NFS_THISCALL StabilizeAtRestEntry(void*, void*);

    math::Calculation CalculateUndersteerFactor();
    math::Calculation CalculateOversteerFactor();
    void PlaceCenterOfGravity(CenterOfGravityArguments& arguments);
    static math::Calculation NFS_THISCALL CalculateUndersteerEntry(void*);
    static void NFS_THISCALL PlaceCenterOfGravityEntry(void*, float, float);

    void ApplyAerodynamics(AerodynamicArguments& arguments);
    static void NFS_THISCALL ApplyAerodynamicsEntry(
        void*, const void*, float, float, float, float, const void*);

private:
    bool HasLoadedHeatWheel();
    void WarmTireHeat(const ChassisState& state);
    void CoolTireHeat(const ChassisState& state);

    void GatherBodyState(ChassisStateContext& context);
    void GatherControlState(ChassisStateContext& context);
    void GatherOptionalState(ChassisStateContext& context);
    void GatherContactState(ChassisStateContext& context);

    bool TryHoldRestingWheels(ChassisRestContext& context);
    bool CanApplyRestDamping(ChassisRestContext& context);
    void ApplyRestDamping(ChassisRestContext& context);

    void ApplyAerodynamicDrag(AerodynamicContext& context);
    void ApplyAerodynamicDownforce(AerodynamicContext& context);
};

#if defined(__i386__)
static_assert(offsetof(Chassis, field_0) == 0x0);
static_assert(offsetof(Chassis, field_8) == 0x8);
static_assert(offsetof(Chassis, field_34) == 0x34);
static_assert(offsetof(Chassis, field_48) == 0x48);
static_assert(offsetof(Chassis, field_4c) == 0x4c);
static_assert(offsetof(Chassis, field_54) == 0x54);
static_assert(offsetof(Chassis, field_58) == 0x58);
static_assert(offsetof(Chassis, field_5c) == 0x5c);
static_assert(offsetof(Chassis, field_60) == 0x60);
static_assert(offsetof(Chassis, field_64) == 0x64);
static_assert(offsetof(Chassis, field_68) == 0x68);
static_assert(offsetof(Chassis, field_6c) == 0x6c);
static_assert(offsetof(Chassis, field_78) == 0x78);
#endif

}  // namespace nfs::car

namespace nfs::sweep47 {
::nfs::math::Calculation NFS_STDCALL Chassis_ComputeTractionScale(void* state);
using TractionScaleFn = decltype(Chassis_ComputeTractionScale);
}  // namespace nfs::sweep47
