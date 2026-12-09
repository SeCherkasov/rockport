#pragma once

#include "game/car/powertrain/clutch.h"
#include "game/car/powertrain/powertrain_rating_services.h"
#include "game/car/powertrain/shift_event_sink.h"
#include "game/car/powertrain/dragster_engine_simulation_interfaces.h"
#include "game/car/powertrain/dragster_lifecycle_interfaces.h"
#include "game/car/powertrain/engine_shift_interfaces.h"
#include "game/car/powertrain/racer_engine_simulation_interfaces.h"
#include "game/car/powertrain/racer_engine_operating_interfaces.h"

namespace nfs::car {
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
            unsigned char unk_44[0x10];
        };
    };
    volatile float unlimitedMaximum;
    volatile float maximum;
    volatile float minimum;
};
struct __attribute__((may_alias)) RacerBrakeArguments {
    volatile unsigned scale;
    volatile unsigned position;
};
struct __attribute__((may_alias)) RacerTimerArguments {
    volatile float step;
};
struct EngineRacer;
struct NativeSportShiftPort {
    void* table;
    EngineRacer* owner;
};

struct EngineRacer {
    EngineGearChangeTable* volatile gearChangeTable;
    union {
        EngineShiftDriver* volatile shiftDriver;
        DragsterHeatDriver* volatile heatDriver;
    };
    union {
        RacerSimulationOwner* volatile simulationOwner;
        DragsterHeatControl* volatile heatControl;
    };
    EngineGearbox gearbox;
    union {
        RacerChargePort torqueListener;
        DragsterRpmTrack rpmTrack;
    };
    union {
        RacerRpmWobble rpmWobble;
        RacerWobblePort wobbleListener;
        DragsterHeatGate heatGate;
    };
    volatile float driveTorque;
    volatile int selectedGear;
    union {
        volatile float shiftTimer;
        volatile unsigned shiftTimerBits;
    };
    volatile float throttle;
    union {
        volatile float inductionSpool;
        volatile unsigned unk_90Word;
    };
    union {
        volatile float inductionPressure;
        volatile unsigned unk_94Word;
    };
    volatile float boostFraction;
    float upshiftRpm[10];
    float downshiftRpm[10];
    volatile float angularVelocity;
    union {
        volatile float angularAcceleration;
        volatile unsigned angularAccelerationBits;
    };
    volatile float wheelAngularVelocity;
    volatile float nitrousCharge;
    volatile float nitrousFactor;
    union {
        volatile float nitrousRecovery;
        volatile unsigned unk_100;
    };
    volatile float slipError;
    volatile unsigned char braking;
    union {
        volatile float sportShiftHold;
        volatile unsigned sportShiftHoldBits;
    };
    RacerControlSource* volatile controlSource;
    RacerWheelSet* volatile wheelSet;
    RacerTorqueBoost* volatile torqueBoost;
    union {
        PowertrainCollection tireCollection;
        struct {
            void* nosHandleTable;
            void* nosHandleCollection;
            const void* volatile nosRecord;
        };
    };
    union {
        PowertrainCollection nosCollection;
        struct {
            void* inductionHandleTable;
            void* inductionHandleCollection;
            const void* volatile inductionRecord;
        };
    };
    union {
        PowertrainCollection engineCollection;
        struct {
            void* engineHandleTable;
            void* engineHandleCollection;
            EngineRpmLimits* volatile rpmLimits;
        };
    };
    union {
        PowertrainCollection transmissionCollection;
        struct {
            void* transmissionHandleTable;
            void* transmissionHandleCollection;
            union {
                RacerTransmissionRecord* volatile transmissionRecord;
                attrib::Array* volatile gearRatios;
            };
        };
    };
    PowertrainCollection inductionCollection;
    union {
        volatile float displayRpm;
        volatile unsigned displayRpmBits;
    };
    volatile unsigned pendingRatio;
    volatile unsigned shiftState;
    volatile float coastTorque;
    volatile float boostCeilingRpm;
    volatile float maxInductedPower;
    Clutch simulationClutch;
    volatile unsigned char blown;
    ShiftEventSink* shiftEvents;
    NativeSportShiftPort sportShiftPort;
    union {
        volatile float wobbleEndTime;
        volatile float sabotageDeadline;
    };

    PowertrainRatingServices* ratingServices;
    void RefreshRatings();
    void ResolveRatingShiftPoints();
    void ResetRuntimeState();
    bool BlowEngine();
    void Repair();
    static bool BlowEngineEntry(void*);
    RacerSimulationTable* SimulationTable() {
        return reinterpret_cast<RacerSimulationTable*>(gearChangeTable);
    }
    RacerClutchCoupling& SimulationCoupling() { return *reinterpret_cast<RacerClutchCoupling*>(&gearbox); }
    void UpdateShiftTimers(RacerTimerArguments&);
    static void UpdateShiftTimersEntry(void*, float);
    void DecideShift();
    static void DecideShiftEntry(void*);
    bool CommitGear(EngineGearArguments&);
    static unsigned char CommitGearEntry(void*, int, unsigned);
    int SelectGear(volatile int&);
    static int SelectGearEntry(void*, int);
    math::Calculation ShiftDuration(const volatile unsigned&, unsigned&);
    static math::Calculation ShiftDurationEntry(void*, unsigned);
    math::Calculation RatioChange(EngineGearArguments&);
    static math::Calculation RatioChangeEntry(void*, int, int);
    int ShiftPotential(EngineGearArguments&);
    static int ShiftPotentialEntry(void*, int, float);
    static int ChooseShift(EngineRacer*, int, unsigned);
    math::Calculation BlendGearDemand();
    math::Calculation GuessRPM(EngineGearArguments&);
    static math::Calculation GuessRPMEntry(void*, unsigned, int);
    int MatchGear(volatile unsigned&);
    static int MatchGearEntry(void*, unsigned);
    bool RequestSportShift(int);
    static bool RequestSportShiftEntry(void*, int);
    void ChargeNitrous(volatile unsigned&);
    static void ChargeNitrousEntry(void*, float);
    math::Calculation CalculateSpeedometer(EngineGearArguments&);
    math::Calculation ReadSpeedometer();
    static math::Calculation CalculateSpeedometerEntry(void*, unsigned, unsigned);
    static math::Calculation ReadSpeedometerEntry(void*);
    void Simulate(volatile unsigned&);
    static void SimulateEntry(void*, unsigned);
    math::Calculation ReadThrottle();
    static math::Calculation ReadThrottleEntry(void*);
    math::Calculation EngineTorque(volatile unsigned&);
    static math::Calculation EngineTorqueEntry(void*, unsigned);
    math::Calculation GearRatio(const volatile unsigned&);
    math::Calculation GearTorqueScale(const volatile unsigned&);
    static math::Calculation GearRatioEntry(EngineRacer*, unsigned);
    static math::Calculation GearTorqueScaleEntry(EngineRacer*, unsigned);
    unsigned HasFrontDrivenAxle();
    unsigned HasRearDrivenAxle();
    math::Calculation DifferentialAngularVelocity(const volatile unsigned char&);
    static math::Calculation DifferentialAngularVelocityEntry(EngineRacer*, unsigned);
    math::Calculation BrakingTorque(RacerBrakeArguments&);
    static math::Calculation BrakingTorqueEntry(EngineRacer*, unsigned, unsigned);
    math::Calculation DriveWheelSlippage(unsigned&);
    static math::Calculation DriveWheelSlippageEntry(void*);
    unsigned DistributeDriveSpeed(volatile unsigned&);
    unsigned LimitFreeWheelSpeeds(volatile unsigned&);
    static unsigned DistributeDriveSpeedEntry(void*, float);
    static unsigned LimitFreeWheelSpeedsEntry(void*, float);
    void CutLaunchThrottle();
    static void CutLaunchThrottleEntry(void*);
};
static_assert(offsetof(EngineRpmLimits, brakingSamples) == 0x3c);
static_assert(offsetof(EngineRpmLimits, minimum) == 0x5c);
} // namespace nfs::car
