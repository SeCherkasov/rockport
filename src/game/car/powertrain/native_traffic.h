#pragma once
#include "game/car/powertrain/automatic_gear_selection.h"
#include "game/car/powertrain/traffic_engine_interfaces.h"
#include "game/car/powertrain/powertrain_rating_services.h"
namespace nfs::car {
struct EngineTraffic {
    TrafficEngineVehicle* volatile simulationVehicle;
    AutomaticTransmission transmission;
    TrafficRpmMeter torqueListener;
    volatile float driveTorque;
    volatile int selectedGear;
    volatile float shiftHold;
    union {
        AutomaticShiftSchedule schedule;
        struct {
            union {
                volatile unsigned throttleBits;
                volatile float throttle;
            };
            float downshiftRpm[10];
            float upshiftRpm[10];
            union {
                volatile float angularVelocity;
                volatile unsigned angularVelocityBits;
            };
        };
    };
    volatile float targetAngularVelocity;
    volatile unsigned char rpmLimited;
    TrafficEngineSource* volatile simulationSource;
    TrafficEngineOwner* volatile simulationOwner;
    union {
        PowertrainCollection engineCollection;
        struct {
            void* engineHandleTable;
            void* engineHandleCollection;
            union {
                TrafficEngineRecord* volatile simulationRecord;
                AutomaticEngineRecord* volatile automaticEngineRecord;
            };
        };
    };
    union {
        PowertrainCollection transmissionCollection;
        struct {
            void* transmissionHandleTable;
            void* transmissionHandleCollection;
            TrafficTransmissionRecord* volatile transmissionRecord;
        };
    };
    PowertrainCollection inductionCollection;
    union {
        volatile float displayRpm;
        volatile unsigned displayRpmBits;
    };
    volatile float maxInductedTorque;
    volatile float boostCeilingRpm;
    volatile float maxInductedPower;
    void* constructionOwner;
    const PowertrainRatingServices* ratingServices;

    AutomaticShiftSchedule& ShiftSchedule() { return schedule; }
    PowertrainCollection* TorqueCollection() { return &engineCollection; }
    void Simulate(volatile unsigned&);
    static void SimulateEntry(void*, unsigned);
    unsigned SelectGear(const volatile unsigned&);
    static unsigned SelectGearEntry(void*, unsigned);
    void AutoShift();
    static void AutoShiftEntry(void*);
    void AdvanceShifting(volatile unsigned&);
    static void AdvanceShiftingEntry(void*, unsigned);
    math::Calculation GearRatio(const volatile unsigned&);
    math::Calculation GearTorqueScale(const volatile unsigned&);
    static math::Calculation GearRatioEntry(EngineTraffic*, unsigned);
    static math::Calculation GearTorqueScaleEntry(EngineTraffic*, unsigned);
    math::Calculation DifferentialAngularVelocity(unsigned&);
    static math::Calculation DifferentialAngularVelocityEntry(void*);
    math::Calculation BrakingTorque(TrafficBrakeArguments&);
    static math::Calculation BrakingTorqueEntry(void*, unsigned, unsigned);
    math::Calculation TorquePoint(unsigned);
    static math::Calculation TorquePointEntry(void*, unsigned);
    void ResetInitialRpm();
    void Reset();
    void RefreshShiftPoints();
    void ChooseGearForDemand(volatile unsigned&);
    math::Calculation HorsePower();
    math::Calculation ReadSpeedometer();
    static void ResetEntry(void*);
    static void RefreshShiftPointsEntry(void*);
    static void ChooseGearForDemandEntry(void*, float);
    static math::Calculation HorsePowerEntry(void*);
    static math::Calculation ReadSpeedometerEntry(void*);
};
} // namespace nfs::car
