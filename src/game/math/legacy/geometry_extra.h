#pragma once
#include "game/math/calculation.h"
namespace nfs::math {
#if defined(__x86_64__)
void InvertRigidTransformInPlace(void* matrix);
Calculation TimeToClosestApproach(const float* here, const float* there,
                                  const float* hereStep, const float* thereStep,
                                  float* closing);
#endif
void MakeWorldSpaceFace_763b40(void* face, const void* local, const void* matrix);
}
namespace nfs::sweep38 {
void RotationBetweenVectors_48dc80(const float* from, const float* to, float* out);
}
