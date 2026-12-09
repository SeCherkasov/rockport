#pragma once

#include <cstddef>
#include "game/car/suspension/suspension_base.h"

namespace nfs::car {
union RacerSuspensionStep;
struct RacerSuspensionFrame;
struct RacerSteeringArguments;
union RacerSteeringInput;
struct RacerHumanSteeringFrame;
struct RacerSteeringRangeArguments;
struct RacerSteeringRangeFrame;
union RacerImpactArguments;
struct RacerImpactFrame;
union RacerWheelSpeedArguments;
union RacerDriftInput;
union RacerWheelControlInput;
struct RacerWheelControlFrame;
struct RacerWheelSpeedPublication;
struct ChassisState;
union ChassisStateScalar;
union __attribute__((may_alias)) RacerControlScalar { volatile float value; volatile unsigned bits; };

// SuspensionRacer, as its methods read it. The base is the head of the
// object; the ISuspension part lies at +0x4C and the collision listener at
// +0x90 (the constructor 0x006B1BB0 stores their vtables there). Offsets
// are from the bodies at 0x0068E530..0x006B1DD0; the size is the operand of
// FastMem_Alloc in SuspensionRacer::Construct (0x006B6A10, `push 0x1c4`).
// Offsets written with two types stay At<> in the bodies and are not
// fields here.
// Further fields are from the bodies at 0x006A94B0, 0x006A94D0, 0x006A94F0,
// 0x006A9510, 0x006A9530, 0x006A9550, 0x006A9610, 0x006A96C0, 0x006A9710,
// 0x006A9570.
struct __attribute__((may_alias)) SuspensionRacer {
    static unsigned NFS_THISCALL WheelCount(void* wheelInterface);
    // Receives the +0x4C suspension interface and returns the wide height.
    static long double NFS_THISCALL RideHeight(void* suspension, unsigned wheel)
        __attribute__((force_align_arg_pointer));
    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void*);
    void* Construct(SuspensionConstructionSource* source);
    unsigned MatchWheelSpeeds(RacerWheelSpeedArguments&);
    unsigned PublishWheelAngularSpeed(RacerWheelSpeedPublication&);
    unsigned TuneWheelParameters(const ChassisState&);
    unsigned TuneBorrowedWheelParameters(RacerWheelControlInput&);
    void PrepareWheelControls(RacerWheelControlFrame&);
    void ApplyWheelControls(RacerWheelControlFrame&, unsigned);
    unsigned CompleteWheelControls(RacerWheelControlFrame&);
    static unsigned NFS_THISCALL TuneWheelParametersEntry(SuspensionRacer*, const void*);
    unsigned UpdateDrift(const ChassisState&);
    unsigned AdvanceDrift(RacerDriftInput&);
    static unsigned NFS_THISCALL UpdateDriftEntry(SuspensionRacer*, const void*);
    static unsigned NFS_THISCALL MatchWheelSpeedsEntry(void*, float);
    static unsigned NFS_THISCALL PublishWheelAngularSpeedEntry(void*, unsigned, unsigned);
    void UpdateImpact(RacerImpactArguments&);
    static void NFS_THISCALL CollisionImpactEntry(void* listener, void* contact);
    void SimulateStep(RacerSuspensionStep&);
    static void NFS_THISCALL SimulateStepEntry(void*, float);
    long double CalculateMaximumSteering(RacerSteeringRangeArguments&);
    static long double NFS_THISCALL MaximumSteeringEntry(void*, const void*, int);
    long double CalculateSteeringSpeed(RacerSteeringInput&);
    long double DoHumanSteering(RacerSteeringInput&);
    static long double NFS_THISCALL CalculateSteeringSpeedEntry(void*, const void*);
    static long double NFS_THISCALL HumanSteeringEntry(void*, void*);
    void Steer(RacerSteeringArguments&);
    void WallSteer(ChassisState&);
    long double YawControlLimit(ChassisStateScalar&);
    static void NFS_THISCALL SteerEntry(void*, void*, void*, void*);
    static void NFS_THISCALL WallSteerEntry(void*, void*);
    static long double NFS_THISCALL YawControlLimitEntry(void*, float);
    void Destroy();
    static void* NFS_THISCALL ConstructEntry(void*, void**, void*);
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned);
    static void* DeleteIncoming(SuspensionRacer*, const volatile unsigned char*);
    union { unsigned field_0; volatile unsigned primaryTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; volatile unsigned secondaryTable; };
    unsigned char pad_c[0x28];
    union { void* field_34; SuspensionConstructionOwner* volatile owner; };
    unsigned char pad_38[0xc];
    union { int field_44; volatile int unk_44; };
    union { void* field_48; void* volatile wheelTuningSource; };
    union { unsigned field_4c; volatile unsigned suspensionTable; };
    unsigned char pad_50[0x28];
    float* field_78;
    union {
        unsigned char pad_7c[0x18];
        struct { unsigned char unk_7c[0x14]; volatile unsigned collisionListenerTable; };
    };
    union { unsigned field_94; volatile unsigned listenerTypeTable; };
    union {
        struct {
            unsigned char field_98;
            unsigned char pad_99[7];
            union { void* field_a0; void* volatile steeringAttributes; };
            unsigned char pad_a4[8];
        };
        attrib::CollectionHandle tireAttributes;
    };
    union {
        struct {
            unsigned char field_ac;
            unsigned char pad_ad[3];
            unsigned field_b0;
            unsigned char pad_b4[12];
        };
        attrib::CollectionHandle brakeAttributes;
    };
    union {
        struct { unsigned char field_c0; unsigned char pad_c1[0x13]; };
        attrib::CollectionHandle suspensionAttributes;
    };
    union {
        struct {
            unsigned char field_d4;
            unsigned char pad_d5[7];
            union { void* field_dc; void* volatile transmissionRecord; };
            unsigned char pad_e0[8];
        };
        attrib::CollectionHandle transmissionAttributes;
    };
    union { void* field_e8; void* volatile unkInterface_e8; void* volatile boundInterfaceE8; };
    union { void* field_ec; void* volatile unkInterface_ec; void* volatile boundInterfaceEC; };
    union { void* field_f0; void* volatile unkInterface_f0; void* volatile boundInterfaceF0; };
    union { void* field_f4; void* volatile unkInterface_f4; void* volatile boundInterfaceF4; };
    union {
        unsigned char pad_f8[0x28];
        struct {
            union { volatile unsigned unk_f8; RacerControlScalar driftCharge; };
            union { volatile unsigned unk_fc; volatile unsigned wallSteerGate; volatile unsigned groundedWheels; };
            union { volatile unsigned unk_100; RacerControlScalar lastImpactTime; };
            union { volatile unsigned unk_104; volatile int driftState; };
            union { volatile unsigned unk_108; RacerControlScalar driftFraction; };
            volatile unsigned unk_10c, unk_110, unk_114, unk_118;
            volatile unsigned steeringFirstWord;
        };
    };
    union { unsigned field_120; volatile unsigned steeringFirstResult; };
    union { unsigned field_124; volatile unsigned steeringSecondWord; };
    union { float field_128; RacerControlScalar steeringRange; };
    float field_12c;
    float field_130;
    unsigned char pad_134[0xc];
    union { float field_140; RacerControlScalar averagedSteering; };
    unsigned char pad_144[0x60];
    union { float field_1a4; volatile float impactSeverity; };
    union { float field_1a8; RacerControlScalar wallSteerLeft; };
    union { float field_1ac; RacerControlScalar wallSteerRight; };
    union { float field_1b0; RacerControlScalar yawTractionControl; };
    union {
        struct {
            void* field_1b4;
            void* field_1b8;
            void* field_1bc;
            void* field_1c0;
        };
        void* volatile wheels[4];
    };
private:
    void ResetWheelMatchState();
    void RaiseImpactSeverity(RacerImpactFrame&);
    bool PrepareImpactAxes(RacerImpactFrame&);
    void MarkSideImpact(RacerImpactFrame&);
    void MarkReverseImpact(RacerImpactFrame&);
    bool PrepareSteeringRange(RacerSteeringRangeFrame&, RacerSteeringRangeArguments&);
    void BoostSteeringRange(RacerSteeringRangeFrame&, RacerSteeringRangeArguments&);
    void TuneSteeringRange(RacerSteeringRangeFrame&, RacerSteeringRangeArguments&);
    long double PublishSteeringRange(RacerSteeringRangeFrame&, RacerSteeringRangeArguments&);
    int DriverSteeringKind();
    void PrepareHumanSteering(RacerHumanSteeringFrame&, RacerSteeringInput&);
    void LimitHumanSteering(RacerHumanSteeringFrame&, RacerSteeringInput&);
    void AdvanceHumanSteering(RacerHumanSteeringFrame&, RacerSteeringInput&);
    void PublishHumanSteering(RacerHumanSteeringFrame&, RacerSteeringInput&);
    void PublishWallRotation(ChassisState&, long double);
    long double LeadingYawLimit();
    void UpdateStepTimers(RacerSuspensionFrame&);
    void ApplyAirborneForce(RacerSuspensionFrame&);
    void BeginWheelFrame(RacerSuspensionFrame&);
    void ApplyStepAerodynamics(RacerSuspensionFrame&);
};

static_assert(offsetof(SuspensionRacer, field_0) == 0x0);
static_assert(offsetof(SuspensionRacer, field_8) == 0x8);
static_assert(offsetof(SuspensionRacer, field_34) == 0x34);
static_assert(offsetof(SuspensionRacer, field_44) == 0x44);
static_assert(offsetof(SuspensionRacer, field_48) == 0x48);
static_assert(offsetof(SuspensionRacer, field_4c) == 0x4c);
static_assert(offsetof(SuspensionRacer, field_78) == 0x78);
static_assert(offsetof(SuspensionRacer, field_94) == 0x94);
static_assert(offsetof(SuspensionRacer, field_98) == 0x98);
static_assert(offsetof(SuspensionRacer, field_a0) == 0xa0);
static_assert(offsetof(SuspensionRacer, field_ac) == 0xac);
static_assert(offsetof(SuspensionRacer, field_b0) == 0xb0);
static_assert(offsetof(SuspensionRacer, field_c0) == 0xc0);
static_assert(offsetof(SuspensionRacer, field_d4) == 0xd4);
static_assert(offsetof(SuspensionRacer, field_dc) == 0xdc);
static_assert(offsetof(SuspensionRacer, field_e8) == 0xe8);
static_assert(offsetof(SuspensionRacer, field_ec) == 0xec);
static_assert(offsetof(SuspensionRacer, field_f0) == 0xf0);
static_assert(offsetof(SuspensionRacer, field_f4) == 0xf4);
static_assert(offsetof(SuspensionRacer, field_120) == 0x120);
static_assert(offsetof(SuspensionRacer, field_124) == 0x124);
static_assert(offsetof(SuspensionRacer, field_128) == 0x128);
static_assert(offsetof(SuspensionRacer, field_12c) == 0x12c);
static_assert(offsetof(SuspensionRacer, field_130) == 0x130);
static_assert(offsetof(SuspensionRacer, field_140) == 0x140);
static_assert(offsetof(SuspensionRacer, field_1a4) == 0x1a4);
static_assert(offsetof(SuspensionRacer, field_1a8) == 0x1a8);
static_assert(offsetof(SuspensionRacer, field_1ac) == 0x1ac);
static_assert(offsetof(SuspensionRacer, field_1b0) == 0x1b0);
static_assert(offsetof(SuspensionRacer, field_1b4) == 0x1b4);
static_assert(offsetof(SuspensionRacer, field_1b8) == 0x1b8);
static_assert(offsetof(SuspensionRacer, field_1bc) == 0x1bc);
static_assert(offsetof(SuspensionRacer, field_1c0) == 0x1c0);

static_assert(offsetof(SuspensionRacer, collisionListenerTable) == 0x90);
static_assert(offsetof(SuspensionRacer, tireAttributes) == 0x98);
static_assert(offsetof(SuspensionRacer, brakeAttributes) == 0xac);
static_assert(offsetof(SuspensionRacer, suspensionAttributes) == 0xc0);
static_assert(offsetof(SuspensionRacer, transmissionAttributes) == 0xd4);
static_assert(offsetof(SuspensionRacer, transmissionRecord) == 0xdc);
static_assert(offsetof(SuspensionRacer, yawTractionControl) == 0x1b0);
static_assert(offsetof(SuspensionRacer, wheelTuningSource) == 0x48);
static_assert(offsetof(SuspensionRacer, steeringFirstWord) == 0x11c);
static_assert(offsetof(SuspensionRacer, wheels) == 0x1b4);
static_assert(sizeof(RacerControlScalar) == 4);
static_assert(offsetof(SuspensionRacer, steeringAttributes) == 0xa0);
static_assert(offsetof(SuspensionRacer, wallSteerGate) == 0xfc);
static_assert(offsetof(SuspensionRacer, steeringFirstResult) == 0x120);
static_assert(offsetof(SuspensionRacer, steeringSecondWord) == 0x124);
static_assert(offsetof(SuspensionRacer, steeringRange) == 0x128);
static_assert(offsetof(SuspensionRacer, wallSteerLeft) == 0x1a8);
static_assert(offsetof(SuspensionRacer, wallSteerRight) == 0x1ac);
static_assert(sizeof(SuspensionRacer) == 0x1c4);
static_assert(offsetof(SuspensionRacer, lastImpactTime) == 0x100);
static_assert(offsetof(SuspensionRacer, driftCharge) == 0xf8);
static_assert(offsetof(SuspensionRacer, groundedWheels) == 0xfc);
static_assert(offsetof(SuspensionRacer, driftState) == 0x104);
static_assert(offsetof(SuspensionRacer, driftFraction) == 0x108);
static_assert(offsetof(SuspensionRacer, averagedSteering) == 0x140);
static_assert(offsetof(SuspensionRacer, impactSeverity) == 0x1a4);

static_assert(offsetof(SuspensionRacer, boundInterfaceE8) == 0xe8);
static_assert(offsetof(SuspensionRacer, boundInterfaceEC) == 0xec);
static_assert(offsetof(SuspensionRacer, boundInterfaceF0) == 0xf0);
static_assert(offsetof(SuspensionRacer, boundInterfaceF4) == 0xf4);

}  // namespace nfs::car
