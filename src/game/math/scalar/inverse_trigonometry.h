#pragma once

#include "game/math/calculation.h"

namespace nfs::math {

// The original angle calculations carry their result in extended precision.
Calculation ArcSine(Calculation value);
Calculation ArcCosine(Calculation value);

} // namespace nfs::math
