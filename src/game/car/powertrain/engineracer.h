#if defined(__x86_64__)
#include "game/car/powertrain/native_racer.h"
#else
#pragma once

#include "core/original.h"
#include "game/car/powertrain/racer_engine_operating_interfaces.h"
#include "game/car/powertrain/racer_engine_construction_interfaces.h"
#include "game/car/powertrain/engine_shift_interfaces.h"
#include "game/car/powertrain/clutch.h"
#include "game/car/powertrain/racer_engine_simulation_interfaces.h"
#include "game/car/powertrain/engine_drivetrain.h"
#include <cstddef>

namespace nfs::attrib { struct Array; }

namespace nfs::car {

struct RacerTimerArguments;

// Original stack words reused by ratio/RPM operations, not private copies.
struct __attribute__((may_alias)) EngineGearArguments {
    volatile unsigned first;
    volatile unsigned second;
};
struct __attribute__((may_alias)) EngineRpmLimits {
    union {
        unsigned char unk_00[0x54];
        struct {
            unsigned char unk_00_braking[0x3c];
            attrib::Array brakingSamples;
            unsigned char unk_44_braking[0x10];
        };
    };
    volatile float unlimitedMaximum;
    volatile float maximum;
    volatile float minimum;
};
static_assert(offsetof(EngineRpmLimits, unlimitedMaximum) == 0x54);
static_assert(offsetof(EngineRpmLimits, maximum) == 0x58);
static_assert(offsetof(EngineRpmLimits, minimum) == 0x5c);
static_assert(sizeof(EngineGearArguments) == 8);
static_assert(offsetof(EngineRpmLimits, brakingSamples) == 0x3c);
struct __attribute__((may_alias)) RacerBrakeArguments {
    volatile unsigned scale;
    volatile unsigned position;
};
static_assert(sizeof(RacerBrakeArguments) == 8);
static_assert(offsetof(RacerBrakeArguments, position) == 4);

// EngineRacer, as its methods read it, from the object base.
// Proven simulation words have volatile views; legacy aliases remain for
// unchanged consumers. Unproven bytes retain their original padding names.
// The constructor 0x006B37B0 stores the vtables at +0x0, +0x8, +0x4C,
// +0x54, +0x5C, +0x60, +0x68, +0x70 and +0x78; 0x006B6D30 allocates it
// with `push 0x1ac`. A method that is a slot of one of the later tables
// gets `this` that far above the base. EngineDragster (0x006B3B30) is
// built on it and shares the methods.
struct EngineRacer {
    union { EngineGearChangeTable* volatile gearChangeTable; volatile unsigned primaryTable; };
    union {
        unsigned char unk_04[0x30];
        struct {
            unsigned char unk_04_construction[4];
            volatile unsigned secondaryTable;
            unsigned char unk_0c_construction[0x28];
        };
    };
    union { void* field_34; EngineShiftDriver* volatile shiftDriver; RacerConstructionOwner* volatile constructionOwner; };
    unsigned char pad_38[0xc];
    union { int field_44; volatile int unk_44; };
    union { void* field_48; RacerSimulationOwner* volatile simulationOwner; };
    union {
        struct { EngineGearbox gearbox; void* field_50; };
        sim::RegisteredInterface shiftListener;
    };
    union {
        struct { unsigned char pad_54[4]; void* field_58; };
        sim::RegisteredInterface torqueListener;
    };
    union {
        struct { unsigned char pad_5c[8]; void* field_64; };
        struct { volatile unsigned unk_5cTable; sim::RegisteredInterface unk_60Listener; };
    };
    union {
        struct { unsigned char pad_68[4]; void* field_6c; };
        sim::RegisteredInterface unk_68Listener;
    };
    union {
        struct { unsigned char pad_70[4]; void* field_74; };
        sim::RegisteredInterface unk_70Listener;
    };
    union {
        struct { union { unsigned char pad_78[4]; RacerRpmWobble rpmWobble; }; void* field_7c; };
        sim::RegisteredInterface wobbleListener;
    };
    union { unsigned char pad_80[4]; volatile float driveTorque; };
    volatile int selectedGear;
    union { volatile float shiftTimer; volatile unsigned shiftTimerBits; };
    union { unsigned char unk_8c[0x60];
        struct { volatile float throttle; unsigned char unk_90[0x5c]; };
        struct {
            unsigned char unk_8c_construction[4];
            volatile unsigned unk_90Word;
            volatile unsigned unk_94Word;
            volatile float boostFraction;
            float upshiftRpm[10];
            float downshiftRpm[10];
        };
    };
    union { float field_ec; volatile float angularVelocity; };
    union { int field_f0; volatile float angularAcceleration; volatile unsigned angularAccelerationBits; };
    union { unsigned char pad_f4[4]; volatile float wheelAngularVelocity; };
    union { float field_f8; volatile float unk_f8; volatile float nitrousCharge; };
    union { float field_fc; volatile float nitrousFactor; };
    union { unsigned char pad_100[4]; volatile unsigned unk_100; };
    union { int field_104; volatile float slipError; };
    union { unsigned char field_108; volatile unsigned char braking; };
    union {
        unsigned char pad_109[7];
        struct __attribute__((packed)) {
            unsigned char unk_109[3];
            union {
                volatile unsigned unk_10c;
                volatile unsigned sportShiftHoldBits;
                volatile float sportShiftHold;
            };
        };
    };
    union { void* field_110; RacerControlSource* volatile controlSource; };
    union { void* field_114; RacerWheelSet* volatile wheelSet; };
    union { void* field_118; RacerTorqueBoost* volatile torqueBoost; };
    union {
        struct {
            unsigned char pad_11c[0x8];
            union { void* field_124; RacerConstructionTireRecord* volatile constructionTireRecord; };
            unsigned char pad_128[0x10];
            void* field_138;
            union { unsigned char pad_13c[0x10];
                struct { unsigned char unk_13c[8]; unsigned char torqueCollection[8]; };
            };
            EngineRpmLimits* volatile rpmLimits;
            unsigned char unk_150[0x10];
            union { attrib::Array* volatile gearRatios;
                    RacerTransmissionRecord* volatile transmissionRecord; };
            union { unsigned char unk_164[0x20];
                struct { unsigned char unk_164_simulation[0x1c];
                    union { volatile float displayRpm; volatile unsigned displayRpmBits; };
                };
            };
        };
        struct {
            attrib::CollectionHandle tireCollection;
            attrib::CollectionHandle nosCollection;
            attrib::CollectionHandle engineCollection;
            attrib::CollectionHandle transmissionCollection;
            attrib::CollectionHandle inductionCollection;
            unsigned char unk_180_construction[4];
        };
    };
    volatile unsigned pendingRatio;
    volatile unsigned shiftState;
    union { int field_18c; volatile float coastTorque; };
    union { unsigned char pad_190[8];
        struct { volatile float boostCeilingRpm; union { unsigned char unk_194[4]; volatile unsigned unk_194Word; volatile float maxInductedPower; }; };
    };
    union {
        struct { int field_198; int field_19c; int field_1a0; };
        Clutch simulationClutch;
    };
    union {
        struct { union { unsigned char field_1a4; volatile unsigned char unk_1a4Byte; }; unsigned char pad_1a5[7]; };
        struct { unsigned char unk_1a4[4]; union { volatile float wobbleEndTime; volatile float sabotageDeadline; }; };
    };

    void Destroy();
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned flags);

    void RefreshBehaviorBindings(const void* message);
    static void NFS_THISCALL RefreshBehaviorBindingsEntry(void*, const void* message);

    static int NFS_THISCALL ChooseShift(EngineRacer*, int gear, unsigned argument);
    void DecideShift();
    static void NFS_THISCALL DecideShiftEntry(void*);

    void UpdateShiftTimers(RacerTimerArguments&);
    static void NFS_THISCALL UpdateShiftTimersEntry(void*, float step);

    void CutLaunchThrottle();
    static void NFS_THISCALL CutLaunchThrottleEntry(void*);

    void RefreshRatings();
    static void NFS_THISCALL RefreshRatingsEntry(void*);

    int ResetRuntimeState();
    static int NFS_THISCALL ResetRuntimeStateEntry(void*);
    bool BlowEngine();
    // Native wobble interface receiver is whole EngineRacer +0x78.
    static bool NFS_THISCALL BlowEngineEntry(void* adjusted);

    long double HorsePower();
    long double ShiftDuration(const volatile unsigned& originalIndex, unsigned& physicalReply);
    static long double NFS_THISCALL ShiftDurationEntry(void*, unsigned);
    long double GearRatio(const volatile unsigned& originalIndex);
    long double GearTorqueScale(const volatile unsigned& originalIndex);
    unsigned HasFrontDrivenAxle();
    unsigned HasRearDrivenAxle();
    static unsigned NFS_THISCALL HasFrontDrivenAxleEntry(EngineRacer*);
    static unsigned NFS_THISCALL HasRearDrivenAxleEntry(EngineRacer*);
    long double DifferentialAngularVelocity(const volatile unsigned char& clamped);
    long double BrakingTorque(RacerBrakeArguments& incoming);
    static long double NFS_THISCALL GearRatioEntry(EngineRacer*, unsigned);
    static long double NFS_THISCALL GearTorqueScaleEntry(EngineRacer*, unsigned);
    static long double NFS_THISCALL DifferentialAngularVelocityEntry(EngineRacer*, unsigned);
    static long double NFS_THISCALL BrakingTorqueEntry(EngineRacer*, unsigned, unsigned);
    void Sabotage(volatile unsigned& originalDelay);
    long double EngineTorque(volatile unsigned& originalRpm);
    int ShiftPotential(EngineGearArguments& incoming);
    long double CalculateSpeedometer(EngineGearArguments& incoming);
    long double ReadSpeedometer();
    unsigned DistributeDriveSpeed(volatile unsigned& originalTarget);
    unsigned LimitFreeWheelSpeeds(volatile unsigned& originalLimit);
    static unsigned NFS_THISCALL DistributeDriveSpeedEntry(void*, float target);
    static unsigned NFS_THISCALL LimitFreeWheelSpeedsEntry(void*, float limit);
    long double DriveWheelSlippage(unsigned& physicalReply);
    static long double NFS_THISCALL DriveWheelSlippageEntry(void*);
    long double ReadThrottle();
    void ChargeNitrous(volatile unsigned& originalAmount);
    bool RequestSportShift(int gear);
    static long double NFS_THISCALL HorsePowerEntry(void*);
    static void NFS_THISCALL SabotageEntry(void*, float delay);
    static long double NFS_THISCALL EngineTorqueEntry(void*, unsigned rpm);
    static int NFS_THISCALL ShiftPotentialEntry(void*, int gear, float speed);
    static long double NFS_THISCALL CalculateSpeedometerEntry(void*, unsigned rpm, unsigned gear);
    static long double NFS_THISCALL ReadSpeedometerEntry(void*);
    static long double NFS_THISCALL ReadThrottleEntry(void*);
    static void NFS_THISCALL ChargeNitrousEntry(void*, float amount);
    static bool NFS_THISCALL RequestSportShiftEntry(void*, int gear);

    EngineRacer* Construct(RacerConstructionSource* source);
    static void* NFS_THISCALL ConstructEntry(void*, unsigned source);

    void Simulate(volatile unsigned& originalStep);
    static void NFS_THISCALL SimulateEntry(void*, unsigned step);
    RacerSimulationTable* SimulationTable() {
        return reinterpret_cast<RacerSimulationTable*>(gearChangeTable);
    }
    RacerClutchCoupling& SimulationCoupling() {
        return *reinterpret_cast<RacerClutchCoupling*>(&gearbox);
    }

    bool CommitGear(EngineGearArguments& incoming);
    static unsigned char NFS_THISCALL CommitGearEntry(void*, int gear, unsigned how);
    // Full-owner road-speed synchronization; native table receives +54 face.
    unsigned MatchRoadSpeed(unsigned speedBits)
        __attribute__((noipa, force_align_arg_pointer));
    static unsigned NFS_THISCALL MatchRoadSpeedEntry(void* adjusted, unsigned speedBits)
        __attribute__((naked, noipa));
    int MatchGear(volatile unsigned& originalSpeed);
    static int NFS_THISCALL MatchGearEntry(void*, unsigned speedBits);
    long double RatioChange(EngineGearArguments& incoming);
    long double GuessRPM(EngineGearArguments& incoming);
    int SelectGear(volatile int& originalIndex);
    static long double NFS_THISCALL RatioChangeEntry(void*, int from, int to);
    static long double NFS_THISCALL GuessRPMEntry(void*, unsigned demandBits, int index);
    static int NFS_THISCALL SelectGearEntry(void*, int index);

private:
    static unsigned MatchRoadSpeedIncoming(EngineRacer*,
        const volatile unsigned* originalSpeed, EngineGearArguments* pending, unsigned resetTable)
        __attribute__((noipa, force_align_arg_pointer));
    struct ShiftGradeSelection;
    bool ReadLaunchCutLimit(unsigned index, volatile float& rounded);
    void ApplyLaunchThrottleFade(const volatile float& threshold,
                                const volatile float& spread);
    static void* DeleteIncoming(EngineRacer*, const volatile unsigned char* originalFlags);
    friend struct RacerConstruction;
    friend struct RacerRatingSample;
    void PublishRacerTables();
    void InitializeRacerState();
    void InitializeRacerTail();
    void SelectConstructionTireMode();
    void ResolveRatingShiftPoints();
    void SampleVehicleRatings(attrib::CollectionHandle& vehicle);
    long double BlendGearDemand();
    void* ResolveRacerBehaviorInterface(unsigned selector);
    bool ShiftDecisionBlocked();
    void SelectDownshift(int heldGear);
    void SelectGroundedUpshift();
    void RunTimerShiftDecision();
    void AdvanceShiftTimer(RacerTimerArguments&);
    void AdvanceSportShiftHold(RacerTimerArguments&);
};
static_assert(offsetof(EngineRacer, field_34) == 0x34);
static_assert(offsetof(EngineRacer, field_44) == 0x44);
static_assert(offsetof(EngineRacer, field_48) == 0x48);
static_assert(offsetof(EngineRacer, field_50) == 0x50);
static_assert(offsetof(EngineRacer, field_58) == 0x58);
static_assert(offsetof(EngineRacer, field_64) == 0x64);
static_assert(offsetof(EngineRacer, field_6c) == 0x6c);
static_assert(offsetof(EngineRacer, field_74) == 0x74);
static_assert(offsetof(EngineRacer, field_7c) == 0x7c);
static_assert(offsetof(EngineRacer, field_ec) == 0xec);
static_assert(offsetof(EngineRacer, field_f0) == 0xf0);
static_assert(offsetof(EngineRacer, field_f8) == 0xf8);
static_assert(offsetof(EngineRacer, field_fc) == 0xfc);
static_assert(offsetof(EngineRacer, field_104) == 0x104);
static_assert(offsetof(EngineRacer, field_108) == 0x108);
static_assert(offsetof(EngineRacer, field_110) == 0x110);
static_assert(offsetof(EngineRacer, field_114) == 0x114);
static_assert(offsetof(EngineRacer, field_118) == 0x118);
static_assert(offsetof(EngineRacer, field_124) == 0x124);
static_assert(offsetof(EngineRacer, field_138) == 0x138);
static_assert(offsetof(EngineRacer, field_18c) == 0x18c);
static_assert(offsetof(EngineRacer, field_198) == 0x198);
static_assert(offsetof(EngineRacer, field_19c) == 0x19c);
static_assert(offsetof(EngineRacer, field_1a0) == 0x1a0);
static_assert(offsetof(EngineRacer, field_1a4) == 0x1a4);
static_assert(offsetof(EngineRacer, selectedGear) == 0x84);
static_assert(offsetof(EngineRacer, shiftTimer) == 0x88);
static_assert(offsetof(EngineRacer, rpmLimits) == 0x14c);
static_assert(offsetof(EngineRacer, gearRatios) == 0x160);
static_assert(offsetof(EngineRacer, gearbox) == 0x4c);
static_assert(offsetof(EngineRacer, gearChangeTable) == 0);
static_assert(offsetof(EngineRacer, shiftDriver) == 0x34);
static_assert(offsetof(EngineRacer, pendingRatio) == 0x184);
static_assert(offsetof(EngineRacer, shiftState) == 0x188);
static_assert(offsetof(EngineRacer, simulationOwner) == 0x48);
static_assert(offsetof(EngineRacer, rpmWobble) == 0x78);
static_assert(offsetof(EngineRacer, driveTorque) == 0x80);
static_assert(offsetof(EngineRacer, throttle) == 0x8c);
static_assert(offsetof(EngineRacer, angularVelocity) == 0xec);
static_assert(offsetof(EngineRacer, angularAcceleration) == 0xf0);
static_assert(offsetof(EngineRacer, wheelAngularVelocity) == 0xf4);
static_assert(offsetof(EngineRacer, nitrousFactor) == 0xfc);
static_assert(offsetof(EngineRacer, slipError) == 0x104);
static_assert(offsetof(EngineRacer, braking) == 0x108);
static_assert(offsetof(EngineRacer, controlSource) == 0x110);
static_assert(offsetof(EngineRacer, wheelSet) == 0x114);
static_assert(offsetof(EngineRacer, torqueBoost) == 0x118);
static_assert(offsetof(EngineRacer, torqueCollection) == 0x144);
static_assert(offsetof(EngineRacer, transmissionRecord) == 0x160);
static_assert(offsetof(EngineRacer, displayRpm) == 0x180);
static_assert(offsetof(EngineRacer, coastTorque) == 0x18c);
static_assert(offsetof(EngineRacer, boostCeilingRpm) == 0x190);
static_assert(offsetof(EngineRacer, simulationClutch) == 0x198);
static_assert(offsetof(EngineRacer, wobbleEndTime) == 0x1a8);
static_assert(offsetof(EngineRacer, unk_1a4Byte) == 0x1a4);
static_assert(offsetof(EngineRacer, constructionTireRecord) == 0x124);
static_assert(offsetof(EngineRacer, secondaryTable) == 8);
static_assert(offsetof(EngineRacer, shiftListener) == 0x4c);
static_assert(offsetof(EngineRacer, torqueListener) == 0x54);
static_assert(offsetof(EngineRacer, unk_60Listener) == 0x60);
static_assert(offsetof(EngineRacer, unk_68Listener) == 0x68);
static_assert(offsetof(EngineRacer, unk_70Listener) == 0x70);
static_assert(offsetof(EngineRacer, wobbleListener) == 0x78);
static_assert(offsetof(EngineRacer, boostFraction) == 0x98);
static_assert(offsetof(EngineRacer, upshiftRpm) == 0x9c);
static_assert(offsetof(EngineRacer, downshiftRpm) == 0xc4);
static_assert(offsetof(EngineRacer, tireCollection) == 0x11c);
static_assert(offsetof(EngineRacer, nosCollection) == 0x130);
static_assert(offsetof(EngineRacer, engineCollection) == 0x144);
static_assert(offsetof(EngineRacer, transmissionCollection) == 0x158);
static_assert(offsetof(EngineRacer, inductionCollection) == 0x16c);
static_assert(offsetof(EngineRacer, unk_10c) == 0x10c);
static_assert(offsetof(EngineRacer, maxInductedPower) == 0x194);
static_assert(offsetof(EngineRacer, nitrousCharge) == 0xf8);
static_assert(offsetof(EngineRacer, sportShiftHoldBits) == 0x10c);
static_assert(offsetof(EngineRacer, sportShiftHold) == 0x10c);
static_assert(offsetof(EngineRacer, sabotageDeadline) == 0x1a8);
static_assert(sizeof(EngineRacer) == 0x1ac);

}  // namespace nfs::car

#endif
