#pragma once
#include "core/original.h"

namespace nfs::math {
bool NFS_THISCALL PointInsidePolygon_726af0(void* face, const float* point, float* distance);
unsigned char NFS_THISCALL SegmentCrossesFace_726d20(void* face,
    const void* from, const void* to, void* hit);
unsigned char NFS_THISCALL CrossFaceIfNearer_726e30(void* face, float* best,
    const float* from, const float* to, const float* low, const float* high,
    unsigned char bothSides, float* crossing);
float* TriangleNormal_7676c0(float* result, const float* points);
} // namespace nfs::math
