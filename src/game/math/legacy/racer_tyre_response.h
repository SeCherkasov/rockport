#pragma once
#include "game/math/legacy/loaded_tyre.h"
#include "game/math/calculation.h"
namespace nfs::math {
const SampleTable* RacerTyreLateralCurves();
Calculation RacerTyreLateralForce(void* wheel, const RacerTyreContext&, float along, float turn);
float RacerTyreGate(const void* wheel, float value);
void UpdateRacerTyreLock(void* wheel, const RacerTyreContext&, float step);
void SettleRacerTyre(void* wheel);
} // namespace nfs::math
