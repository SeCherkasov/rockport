#include "game/math/calculation.h"
#pragma once

#include <cstddef>

namespace nfs::math {

// tEnvelope, as its methods read it. Offsets
// written with two types stay At<> in the bodies and are not fields here.
// The size is not known here.
struct tEnvelope {
    float* field_0;
    int field_4;

    // Keep the caller's value cell live across the knot search.
    ::nfs::math::Calculation Evaluate(const volatile float& actualValue);
};

#if !defined(__x86_64__)
static_assert(offsetof(tEnvelope, field_0) == 0x0);
static_assert(offsetof(tEnvelope, field_4) == 0x4);
#endif

}  // namespace nfs::math
