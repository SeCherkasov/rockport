#pragma once
#include "game/math/calculation.h"
#include "game/math/vectors/vector_arithmetic.h"
#include <cstddef>

namespace nfs::math {
// Process-owned path storage. External point arrays retain their four-float stride.
struct CurveChannels {
    void* envelopes[3];
    float phase[3];
    float scale[3];
};
struct Polyline {
    unsigned unk_00;
    int count;
    unsigned unk_08;
    const float* points;
    unsigned unk_10;
    int dirty;
    unsigned unk_18[2];
    float length;
};
struct CubicPath {
    unsigned unk_00;
    int count;
    int kind;
    float* points;
    unsigned unk_10;
    int dirty;
    int room;
    int resolution;
    float length;
    unsigned unk_24;
    int written;
    float* arcTable;
};
static_assert(offsetof(CubicPath, count) == 4);
static_assert(offsetof(CubicPath, kind) == 8);
#if defined(__x86_64__)
void* SampleNativeSpline(void* self, void* result, unsigned parameter, unsigned selector);
void EvaluateNativeSpline(void* self, void* result, float parameter, int selector);
void TakeNativeSplinePoints(void* self, void* result, int first);
void EvaluateNativeCubic(void* self, void* result, unsigned parameter,
                         unsigned selector, const void* matrix);
float* SampleNativePath(void* self, float parameter);
void AccumulateNativePath(void* self, float* result, float whole, float first,
                           float second, float third, float fourth);
void BendNativePath(void* self, float* result, float parameter);
void SplitAndCurve_659db0(void* self, float* result, float parameter);
void BuildArcLengthTable_659ff0(void* self);
float Clamp_6495f0(void* self, float parameter);
Calculation ClampNativeSplineParameter(void* self, float parameter);
float CurveWrap(float value, float period);
inline Calculation CurveDistance(const void* a, const void* b) { return Distance3(static_cast<const float*>(a), static_cast<const float*>(b)); }
inline void CurvePointRaw(void* self, float* result, unsigned bits) { SplitAndCurve_659db0(self, result, __builtin_bit_cast(float, bits)); }
inline void CurveBendRaw(void* self, float* result, unsigned bits) { BendNativePath(self, result, __builtin_bit_cast(float, bits)); }
#endif
} // namespace nfs::math
