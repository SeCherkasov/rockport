#pragma once
#include "game/math/calculation.h"
namespace nfs::math {
// Original entry points: 0x0045F340, 0x005C69A0, 0x0045F640,
// 0x0045F610 and 0x0045F680, respectively. Borrowed contiguous float arrays.
Calculation Distance3(const float* a, const float* b);
Calculation Distance3Reversed(const float* a, const float* b);
float* MultiplyAdd3IntoFirst(float* result, const float* base,
                             const float* direction, float amount);
float* MultiplyAdd2IntoFirst(float* result, const float* base,
                             const float* direction, float amount);
void MultiplyAdd4Through(float* result, const float* base,
                         const float* direction, float scale);
float* Scale4Loose(float* result, const float* source, float scale);
void SineCosineOfTurns(const float* turns, float* sine, float* cosine);
Calculation Length3(const float* value);
Calculation Length4(const float* value);
float Dot3(const float* left, const float* right);
float Dot4(const float* left, const float* right);
float UMath_LengthSquare(const float* v);
const float* Multiply3(const float* left, const float* right, float* result);
} // namespace nfs::math
