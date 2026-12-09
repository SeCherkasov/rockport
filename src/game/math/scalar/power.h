#pragma once

#include "game/math/calculation.h"

namespace nfs::math {

Calculation Power(Calculation base, Calculation exponent);
Calculation PowerOfFloats(const float& base, const float& exponent);

}  // namespace nfs::math
