#pragma once
#include "game/math/sampling/sample_table.h"

namespace nfs::math {
struct SimpleTyreContext {
    const void* driveRows;
    const void* tyreRows;
    const void* owner;
    const volatile int* index;
};
struct RacerTyreContext : SimpleTyreContext {
    const SampleTable* lateralCurves; // Seven successive slip-angle curves.
    const volatile int* lateralMultiplier;
    const volatile float* driveScale;
    const volatile float* brakeScale;
    const volatile float* gripGate;
    const volatile float* responseRate;
    const volatile float* pivotScale;
    const volatile float* lockTorqueScale;
    const volatile float* lockSpeedScale;
};
float UpdateSimpleTyre(void* wheel, const SimpleTyreContext& context, float lateral, float rolling,
                       float longitudinal, float load, float step, float scale);
void StepUnloadedRacerTyre(void* wheel, const RacerTyreContext& context, float step);
float UpdateRacerTyre(void* wheel, const RacerTyreContext& context, float lateral, float rolling, float gate,
                      float load, float step);
} // namespace nfs::math
