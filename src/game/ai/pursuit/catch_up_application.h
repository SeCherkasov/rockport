#pragma once

#include "game/race/status/catch_up_runtime.h"
#include "game/math/calculation.h"

namespace nfs::ai {
struct CatchUpWeightQueries {
    void* context;
    unsigned char (*alternate)(void* context);
    math::Calculation (*scale)(void* context, bool positive, unsigned parameter);
};

// The final AIPerpVehicle catch-up fields, with live callback-visible storage.
void ApplyCatchUp(const race::CatchUpRuntime& race, const race::CatchUpSpeed& speed,
                  const race::CatchUpTuning& tuning, volatile unsigned& flag, float& first, float& weight,
                  const volatile unsigned& parameter, const CatchUpWeightQueries& queries);
} // namespace nfs::ai
