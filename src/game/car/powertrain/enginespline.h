#if defined(__x86_64__)
#include "game/car/powertrain/native_spline.h"
#else
#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/car/powertrain/spline_engine_construction_interfaces.h"
#include "game/car/powertrain/automatic_gear_selection.h"
#include "game/car/powertrain/spline_engine_simulation_interfaces.h"

namespace nfs::car {

// EngineSpline, as its methods read it, from the object base.
// Existing legacy field names are retained for unchanged consumers.
// Automatic selection uses the proven volatile fields and schedule view.
// The constructor 0x006B3EF0 stores the vtables at +0x0, +0x8, +0x4C, +0x54, +0x5C, +0x60;
// a method that is a slot of a later table gets `this` that far above
// the base.
// 0x006B6DA0 allocates it with `push 0x160`.
// Fields at 0x0, 0x8, 0x4C, 0x54, 0x5C, 0x60, 0x70, 0x74, 0xC8 are from the
// bodies at 0x006A0FE0, 0x006A1430.
struct EngineSpline {
    union { unsigned field_0; volatile unsigned primaryTable; SplineSimulationTable* volatile simulationTable; };
    unsigned char pad_4[0x4];
    union { unsigned field_8; volatile unsigned secondaryTable; };
    unsigned char pad_c[0x28];
    union { void* field_34; SplineConstructionOwner* volatile constructionOwner; };
    unsigned char pad_38[0xc];
    union { int field_44; volatile int unk_44; };
    unsigned char pad_48[0x4];
    union {
        struct {
            union { unsigned field_4c; AutomaticTransmission transmission; SplineGearControl simulationGearbox; };
            void* field_50;
        };
        sim::RegisteredInterface shiftListener;
    };
    union {
        struct { unsigned field_54; void* field_58; };
        sim::RegisteredInterface torqueListener;
    };
    union { unsigned field_5c; volatile unsigned unk_5cTable; };
    union {
        struct { unsigned field_60; void* field_64; };
        sim::RegisteredInterface unk_60Listener;
    };
    union { int field_68; volatile int selectedGear; };
    union { int field_6c; volatile int unk_6c; };
    union { unsigned field_70; volatile float shiftHold; };
    union { unsigned field_74; volatile float simulationOutput; };
    union {
        struct { float field_78; unsigned char pad_7c[0x24]; };
        float downshiftRpm[10];
    };
    union {
        struct { float field_a0; unsigned char pad_a4[0x24]; };
        float upshiftRpm[10];
    };
    union { unsigned field_c8; volatile float angularRpm; };
    union { unsigned char field_cc; volatile unsigned char acceleratingRpm; };
    unsigned char pad_cd[0x3];
    union { void* field_d0; SplineThrottleSink* volatile throttleSink; };
    union { void* field_d4; AutomaticShiftWheels* volatile shiftWheels; };
    union {
        struct {
            unsigned char pad_d8[0x8];
            union { void* field_e0; AutomaticEngineRecord* volatile automaticEngineRecord; SplineRpmLimits* volatile rpmLimits; };
            unsigned char pad_e4[0x10];
            union { void* field_f4; SplineDifferentialState* volatile differentialState; };
            union {
                unsigned char pad_f8[0x48];
                struct { unsigned char unk_f8_simulation[0x44]; volatile float currentRpm; };
            };
        };
        struct {
            attrib::CollectionHandle engineCollection;
            attrib::CollectionHandle transmissionCollection;
            attrib::CollectionHandle inductionCollection;
            attrib::CollectionHandle nosCollection;
            attrib::CollectionHandle tireCollection;
            unsigned char unk_13c_construction[4];
        };
    };
    union {
        struct { unsigned char field_140; unsigned char pad_141[0xb]; };
        struct {
            volatile unsigned char requestedRpmMode;
            unsigned char unk_141_simulation[3];
            volatile float requestedRpm;
            volatile float requestedRpmRate;
        };
    };
    union { unsigned char field_14c; volatile unsigned char unk_14c; };
    unsigned char pad_14d[0x3];
    union { int field_150; volatile int unk_150; };
    union { float field_154; volatile float maxInductedTorque; };
    union { unsigned char pad_158[0x4]; volatile float boostCeilingRpm; };
    union { float field_15c; volatile float maxInductedPower; };

    EngineSpline* Construct(SplineConstructionSource* source);
    static void NFS_THISCALL BehaviorChangedEntry(EngineSpline*, const void* message)
        __attribute__((force_align_arg_pointer, noipa));
    void Destroy();
    unsigned ResolveShiftPoints();
    static unsigned NFS_THISCALL ResolveShiftPointsEntry(EngineSpline*);
    unsigned ResetShifting();
    static unsigned NFS_THISCALL ResetShiftingEntry(EngineSpline*);
    static void NFS_THISCALL DestroyEntry(void*);
    static void* NFS_THISCALL DeleteEntry(void*, unsigned flags);
    static void* NFS_THISCALL ConstructEntry(void*, unsigned);

    AutomaticShiftSchedule& ShiftSchedule() {
        return *reinterpret_cast<AutomaticShiftSchedule*>(
            reinterpret_cast<unsigned char*>(this) + 0x74);
    }
    // Publishes the held final sink for the original-argument tail-call front.
    bool Simulate(volatile unsigned& originalStep, SplineSimulationTail& tail);
    static void NFS_THISCALL SimulateEntry(void*, unsigned);

    // Receives the +0x54 interface and publishes the stage-speed state.
    static void NFS_THISCALL ChooseStageSpeed(void* self, float argument)
        __attribute__((force_align_arg_pointer));

    long double DifferentialAngularVelocity(unsigned& physicalReply);
    static long double NFS_THISCALL DifferentialAngularVelocityEntry(void*);
    unsigned SelectGear(const volatile unsigned& originalIndex);
    static unsigned NFS_THISCALL SelectGearEntry(void* transmission, unsigned index);
    void AutoShift();
    long double ShiftDuration(const volatile unsigned& originalIndex, unsigned& physicalReply);
    static long double NFS_THISCALL ShiftDurationEntry(void*, unsigned);
    long double GearRatio(const volatile unsigned& originalIndex);
    static long double NFS_THISCALL GearRatioEntry(EngineSpline*, unsigned);
    static void NFS_THISCALL AutoShiftEntry(void*);

private:
    struct StageSpeedInputs;
    static bool PrepareStageSpeed(void* self, const float& argument, StageSpeedInputs&);
    static void SelectAndPublishStageSpeed(void* self, const float& argument,
                                          const StageSpeedInputs&);
    static void* DeleteIncoming(EngineSpline* engine,
                                const volatile unsigned char* originalFlags);
    friend struct SplineConstruction;
    void PublishSplineTables();
    void InitializeSplineState();
    void InitializeConstructionGear();
    void ResolveConstructionShiftPoints();
    void SampleConstructionRatings(attrib::CollectionHandle& vehicle);
    long double AdvanceRequestedRpm(volatile unsigned& originalStep);
    float SelectSimulationGear();
    void AdvanceSimulationTimer(volatile unsigned& originalStep);
    long double AdvanceDrivenRpm(volatile unsigned& originalStep, float angular);
};
static_assert(offsetof(EngineSpline, field_0) == 0x0);
static_assert(offsetof(EngineSpline, field_8) == 0x8);
static_assert(offsetof(EngineSpline, field_34) == 0x34);
static_assert(offsetof(EngineSpline, field_44) == 0x44);
static_assert(offsetof(EngineSpline, field_4c) == 0x4c);
static_assert(offsetof(EngineSpline, field_50) == 0x50);
static_assert(offsetof(EngineSpline, field_54) == 0x54);
static_assert(offsetof(EngineSpline, field_58) == 0x58);
static_assert(offsetof(EngineSpline, field_5c) == 0x5c);
static_assert(offsetof(EngineSpline, field_60) == 0x60);
static_assert(offsetof(EngineSpline, field_64) == 0x64);
static_assert(offsetof(EngineSpline, field_68) == 0x68);
static_assert(offsetof(EngineSpline, field_6c) == 0x6c);
static_assert(offsetof(EngineSpline, field_70) == 0x70);
static_assert(offsetof(EngineSpline, field_74) == 0x74);
static_assert(offsetof(EngineSpline, field_78) == 0x78);
static_assert(offsetof(EngineSpline, field_a0) == 0xa0);
static_assert(offsetof(EngineSpline, field_c8) == 0xc8);
static_assert(offsetof(EngineSpline, field_cc) == 0xcc);
static_assert(offsetof(EngineSpline, field_d0) == 0xd0);
static_assert(offsetof(EngineSpline, field_d4) == 0xd4);
static_assert(offsetof(EngineSpline, field_e0) == 0xe0);
static_assert(offsetof(EngineSpline, field_f4) == 0xf4);
static_assert(offsetof(EngineSpline, field_140) == 0x140);
static_assert(offsetof(EngineSpline, field_14c) == 0x14c);
static_assert(offsetof(EngineSpline, field_150) == 0x150);
static_assert(offsetof(EngineSpline, field_154) == 0x154);
static_assert(offsetof(EngineSpline, field_15c) == 0x15c);
static_assert(offsetof(EngineSpline, selectedGear) == 0x68);
static_assert(offsetof(EngineSpline, shiftHold) == 0x70);
static_assert(offsetof(EngineSpline, transmission) == 0x4c);
static_assert(offsetof(EngineSpline, automaticEngineRecord) == 0xe0);
static_assert(offsetof(EngineSpline, currentRpm) == 0x13c);
static_assert(offsetof(EngineSpline, requestedRpm) == 0x144);
static_assert(offsetof(EngineSpline, requestedRpmRate) == 0x148);
static_assert(offsetof(EngineSpline, simulationOutput) == 0x74);
static_assert(offsetof(EngineSpline, angularRpm) == 0xc8);
static_assert(offsetof(EngineSpline, throttleSink) == 0xd0);
static_assert(offsetof(EngineSpline, rpmLimits) == 0xe0);
static_assert(offsetof(EngineSpline, differentialState) == 0xf4);
static_assert(offsetof(EngineSpline, shiftListener) == 0x4c);
static_assert(offsetof(EngineSpline, torqueListener) == 0x54);
static_assert(offsetof(EngineSpline, unk_60Listener) == 0x60);
static_assert(offsetof(EngineSpline, downshiftRpm) == 0x78);
static_assert(offsetof(EngineSpline, upshiftRpm) == 0xa0);
static_assert(offsetof(EngineSpline, engineCollection) == 0xd8);
static_assert(offsetof(EngineSpline, transmissionCollection) == 0xec);
static_assert(offsetof(EngineSpline, inductionCollection) == 0x100);
static_assert(offsetof(EngineSpline, nosCollection) == 0x114);
static_assert(offsetof(EngineSpline, tireCollection) == 0x128);
static_assert(offsetof(EngineSpline, maxInductedTorque) == 0x154);
static_assert(offsetof(EngineSpline, boostCeilingRpm) == 0x158);
static_assert(offsetof(EngineSpline, maxInductedPower) == 0x15c);
static_assert(sizeof(EngineSpline) == 0x160);

}  // namespace nfs::car

#endif
