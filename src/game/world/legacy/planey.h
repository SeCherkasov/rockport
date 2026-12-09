#pragma once
#include "game/math/calculation.h"

namespace nfs::sweep04 {

// 0x00767790: cdecl, three pointers, unrounded ST(0); callers own their stores.
nfs::math::Calculation WWorldMath_GetPlaneY(const float* normal, const void* next,
                                const float* other);
using PlaneHeightFn = decltype(WWorldMath_GetPlaneY);

}  // namespace nfs::sweep04
