#pragma once

#include "game/math/calculation.h"

namespace nfs::world {

// Borrowed float records; outputs retain the original publication order.
void SweepColliderBounds(const float* position, float* probe, const float* last, const float* previous,
                         bool moving, float radius, float* outRadius);
void CalculateCollisionInstancePosition(const void* instance, float* output);
void PublishUprightNormal(const void* triangle, float* normal);
unsigned char MakeSegmentSpace(const void* at, const void* from, void* matrix);
math::Calculation PlaneHeight(const float* normal, const float* point, const float* query);

} // namespace nfs::world
