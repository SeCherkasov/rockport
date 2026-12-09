#pragma once
#include "game/math/calculation.h"

namespace nfs::car {
struct ChassisState;

math::Calculation MaximumChassisSlip(const ChassisState& state);
math::Calculation ChassisLateralGripScale(const ChassisState& state);
void UpdateChassisTireHeat(void* wheelList, volatile float& blend, const ChassisState& state);
} // namespace nfs::car
