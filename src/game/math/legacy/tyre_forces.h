#pragma once
#include "game/math/sampling/sample_table.h"
namespace nfs::math {
// Live attribute rows, the per-wheel row index and the externally supplied
// lateral grip curve. None of these pointers is an encoded original address.
struct TyreForceTables {
    const void* driveRows;
    const void* tyreRows;
    const SampleTable* lateralGrip;
    const volatile int* index;
    // The steered model reads these mutable tuning values only in its
    // corresponding torque branches. The direct model does not read them.
    const volatile float* driveScale = nullptr;
    const volatile float* brakeScale = nullptr;
};
void RefreshMotionState(void* wheel, const TyreForceTables&, float lateral, float rolling, float load);
void UpdateTyreForces(void* wheel, const TyreForceTables&, float lateral, float rolling, float load);
} // namespace nfs::math
