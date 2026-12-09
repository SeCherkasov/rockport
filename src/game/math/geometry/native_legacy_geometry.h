#pragma once
#include "game/math/geometry/legacy_geometry.h"

namespace nfs::math {
// Binary32 records with native process pointers. Bodies also compile for the
// original i686 comparison ABI; legacy entry thunks remain in geom*.cpp.
bool PointInsideWindingNegativeBody(const float*, const void*);
bool PointInsideWindingPositiveBody(const float*, const void*);
bool PointInsideTriangleXZBody(const void*, const void*);
void NormaliseThreeBody(float*, const float*);
float* NormaliseThreeOrCopyBody(const float*, float*);
void LerpThreeBody(float*, const float*, const float*, float);
void PublishSlopeIfSteepBody(void*, float);
void ClampVectorInPlaceBody(float*, const float*, const float*);
void ClampCurveEndsBody(void*, float);
void PickLongestRowXZBody(const void*, void*, void*);
void ExpandShortTriplesFromBaseBody(const void*, unsigned, const void*, void*);
bool IntersectSegmentsXZBody(const void*, const void*, void*);
void TransformBoundsInPlaceBody(const void*, void*, void*);
bool SegmentsCrossBody(float,float,float,float,float,float,float,float);

#if defined(__x86_64__)
bool PointInsideWindingNegative(const float*, const void*);
bool PointInsideWindingPositive(const float*, const void*);
bool PointInsideTriangleXZ(const void*, const void*);
void NormaliseThree(float*, const float*);
float* NormaliseThreeOrCopy(const float*, float*);
void LerpThree(float*, const float*, const float*, float);
void PublishSlopeIfSteep(void*, float);
void ClampVectorInPlace(float*, const float*, const float*);
void ClampCurveEnds(void*, float);
void PickLongestRowXZ(const void*, void*, void*);
void ExpandShortTriplesFromBase(const void*, unsigned, const void*, void*);
bool IntersectSegmentsXZ(const void*, const void*, void*);
void TransformBoundsInPlace(const void*, void*, void*);
bool SegmentsCross(float,float,float,float,float,float,float,float);
#endif
} // namespace nfs::math
