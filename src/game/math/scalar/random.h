#pragma once
#include "game/math/calculation.h"

namespace nfs::math {
Calculation RandomScaled(float scale);
unsigned RandomBelow(unsigned bound);
// Preserve the generator's zero-bound behavior and wrap its full-word reply.
unsigned RandomOneBased(unsigned bound);
} // namespace nfs::math
