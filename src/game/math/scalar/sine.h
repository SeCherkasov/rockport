#pragma once

#include "game/math/calculation.h"

namespace nfs::math {

// 0x0045DB30: cdecl, low unsigned word in one stack DWORD, wide ST0 reply.
Calculation SineOfPackedAngle(unsigned short angle);
// 0x0045DBF0: cdecl, full raw stack DWORD, wide ST0 reply via the sine tail.
Calculation CosineOfPackedAngle(unsigned angle);
using CosineOfPackedAngleFn = decltype(CosineOfPackedAngle);
// 0x0045DBD0: cdecl, one float DWORD, wide ST0 reply, no callee stack cleanup.
Calculation SineOfRadians(float radians);

}  // namespace nfs::math

namespace nfs::shape26 {
using ::nfs::math::Calculation;

// 0x004667A0 / 0x004692A0: cdecl, one raw DWORD, wide ST0 quotient.
Calculation TangentOfPackedAngle(unsigned angle);
using TangentOfPackedAngleFn = decltype(TangentOfPackedAngle);

}  // namespace nfs::shape26
