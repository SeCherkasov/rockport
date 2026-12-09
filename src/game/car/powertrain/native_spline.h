#pragma once

#include "game/car/powertrain/automatic_gear_selection.h"
#include "game/car/powertrain/spline_engine_simulation_interfaces.h"

namespace nfs::car {

// Native live state. Fixed-size attribute payloads stay in the record types;
// pointers and interface subobjects use the host ABI rather than i686 offsets.
struct EngineSpline {
    SplineSimulationTable* volatile simulationTable;
    union {
        AutomaticTransmission transmission;
        SplineGearControl simulationGearbox;
    };
    struct {
        void* table;
    } torqueListener;
    volatile int selectedGear;
    volatile int unk_6c;
    volatile float shiftHold;
    union {
        AutomaticShiftSchedule schedule;
        struct {
            volatile float simulationOutput;
            float downshiftRpm[10];
            float upshiftRpm[10];
            volatile float angularRpm;
        };
    };
    volatile unsigned char acceleratingRpm;
    SplineThrottleSink* volatile throttleSink;
    AutomaticShiftWheels* volatile shiftWheels;
    union {
        PowertrainCollection engineCollection;
        struct {
            void* engineHandleTable;
            void* engineHandleCollection;
            union {
                SplineRpmLimits* volatile rpmLimits;
                AutomaticEngineRecord* volatile automaticEngineRecord;
            };
        };
    };
    union {
        PowertrainCollection transmissionCollection;
        struct {
            void* transmissionHandleTable;
            void* transmissionHandleCollection;
            SplineDifferentialState* volatile differentialState;
        };
    };
    PowertrainCollection inductionCollection;
    PowertrainCollection nosCollection;
    PowertrainCollection tireCollection;
    volatile float currentRpm;
    volatile unsigned char requestedRpmMode;
    volatile float requestedRpm;
    volatile float requestedRpmRate;
    volatile unsigned char unk_14c;
    volatile int unk_150;
    volatile float maxInductedTorque;
    volatile float boostCeilingRpm;
    volatile float maxInductedPower;

    AutomaticShiftSchedule& ShiftSchedule() { return schedule; }
    bool Simulate(volatile unsigned&, SplineSimulationTail&);
    static void SimulateEntry(void*, unsigned);
    unsigned SelectGear(const volatile unsigned&);
    static unsigned SelectGearEntry(void*, unsigned);
    void AutoShift();
    static void AutoShiftEntry(void*);
    math::Calculation GearRatio(const volatile unsigned&);
    static math::Calculation GearRatioEntry(EngineSpline*, unsigned);
    math::Calculation DifferentialAngularVelocity(unsigned&);
    static math::Calculation DifferentialAngularVelocityEntry(void*);
    static void ChooseStageSpeed(void* torqueInterface, float);
    unsigned ResolveShiftPoints();
    unsigned ResetShifting();
    static unsigned ResolveShiftPointsEntry(EngineSpline*);
    static unsigned ResetShiftingEntry(EngineSpline*);

  private:
    math::Calculation AdvanceRequestedRpm(volatile unsigned&);
    float SelectSimulationGear();
    void AdvanceSimulationTimer(volatile unsigned&);
    math::Calculation AdvanceDrivenRpm(volatile unsigned&, float);
};

} // namespace nfs::car
