#pragma once
#include "game/car/powertrain/native_racer.h"
#include "game/car/powertrain/dragster_shift_boost_interfaces.h"
namespace nfs::car {
struct EngineDragster : EngineRacer {
    DragsterTorqueFactor torqueFactor;
    union {
        volatile unsigned bits;
        volatile float value;
    } shiftStrength;
    volatile float bonusDuration;
    volatile float bonusStrength;
    volatile float normalizedRpm;
    union {
        volatile float torquePenalty;
        volatile unsigned blownTorqueBits;
    };
    union {
        void* volatile heatStatusEntry;
        RacerWheelSet* volatile shiftGradeWheels;
    };
    void ResetShiftBoost();
    bool BlowShiftBoost();
    void Repair();
    static bool BlowShiftBoostEntry(void*);
    math::Calculation OptimalShiftRange(volatile unsigned&);
    math::Calculation BoostedTorque(volatile unsigned&);
    math::Calculation ShiftBonus(DragsterBonusArguments&);
    math::Calculation CurrentShiftBoost();
    static math::Calculation OptimalShiftRangeEntry(void*, unsigned);
    static math::Calculation BoostedTorqueEntry(void*, unsigned);
    static math::Calculation ShiftBonusEntry(void*, unsigned, unsigned, unsigned);
    static math::Calculation CurrentShiftBoostEntry(void*);
    int ShiftGear(volatile unsigned&);
    static int ShiftGearEntry(void*, int);
    void GrantPerfectShift();
    void PostShiftEvent(bool, volatile unsigned&);
    void Simulate(volatile unsigned&);
    static void SimulateEntry(void*, unsigned);
    bool HeatUpdateAllowed();
    void ComputeHeat(volatile unsigned&);
    static void ComputeHeatEntry(void*, float);
    void AdvanceShiftBonus(volatile unsigned&);
    void PublishRpmFraction(volatile unsigned&);
};
} // namespace nfs::car
