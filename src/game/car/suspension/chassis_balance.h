#pragma once

#include "game/car/suspension/chassis.h"
#include "game/car/suspension/chassis_balance_view.h"
#include <cstddef>

namespace nfs::car {
// Original two physical words of 68D800. The first is reused twice as F32
// scratch, including across the wheel-list callback; height is read later.

static_assert(sizeof(CenterOfGravityArguments) == 8);
static_assert(offsetof(CenterOfGravityArguments, heightInches) == 4);
using CenterOfGravityFn = decltype(Chassis::PlaceCenterOfGravityEntry);
}  // namespace nfs::car
