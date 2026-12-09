#pragma once

#include "game/math/calculation.h"

namespace nfs::math {

// 0x005C5E80 and its identical leaves: one float stack argument, caller
// cleanup, and the unrounded FSQRT result in ST(0).
Calculation SquareRootRaw(float value);
using SquareRootRawFn = decltype(SquareRootRaw);

// 0x0040FE20: cdecl, source and destination pointers on stack, bare ret.
// EAX is destination; ST(0) is empty. Squared length rounds before the gate.
float* NormaliseIntoGated(const float* source, float* destination);
using NormaliseIntoGatedFn = float*(const float* source, float* destination);

// 0x0045F3C0: cdecl; both arguments are two-component vectors.
void NormalisePlanar(float* result, const float* source);

}  // namespace nfs::math
