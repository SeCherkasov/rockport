#pragma once

#include <cstddef>

namespace nfs::math {

struct TurnUnits {
    float radiansPerTurn;
    float turnsPerRadian;
};

static_assert(offsetof(TurnUnits, turnsPerRadian) == 4);
static_assert(sizeof(TurnUnits) == 8);

// The original x87 operations consume binary32 operands without narrowing
// their result. Keep the conversion pair in one object at the same offsets.
extern const float piRadians;
extern const TurnUnits turnUnits __asm__("nfs_math_turn_units");

}  // namespace nfs::math
