#pragma once

#include "game/math/calculation.h"

namespace nfs::math {
float Clamp_401d70(float value, float low, float high);
Calculation LengthOf_410180(const float* vector);
Calculation RandomScaledFrom_45d9e0(float scale, unsigned* state);
using LengthOf_410180Fn = decltype(LengthOf_410180);
}  // namespace nfs::math
