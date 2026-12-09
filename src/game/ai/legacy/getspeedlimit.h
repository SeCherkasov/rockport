#pragma once

#include "game/math/calculation.h"

namespace nfs::ai {
long double GetSpeedLimit(float first, float second, float third, float rate);
math::Calculation SignedRampWithCaps_40a560(float first, float second);
using GetSpeedLimitFn = decltype(GetSpeedLimit);
}  // namespace nfs::ai
