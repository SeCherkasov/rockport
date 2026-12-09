#pragma once

#include "core/original.h"

namespace nfs::world {

// 0x00765770: segment and spline on stack, ret 0x8; incoming ECX unused.
// Builds the spline through 0x005D0BF0; callers consume no EAX or ST(0).
void NFS_STDCALL BuildSegmentSpline_765770(void* segment, void* spline);

// 0x0076E0D0: five stack words, ret 0x14, incoming ECX overwritten.
// EAX carries out; the parameter is a float word and the x87 stack is empty.
float* NFS_STDCALL EvaluateSegmentCurve_76e0d0(
    const float* start, const float* end, void* segment, float amount, float* out);

// 0x0077B810: four stack words, ret 0x10, ECX unused; no consumed result.
void NFS_STDCALL PointAndVector_77b810(void* segment, float amount,
                                     float* point, float* direction);

}  // namespace nfs::world

namespace nfs::math {

// 0x007647E0: ECX is the segment, one output pointer on stack, ret 0x4.
// End-control bytes use their own scale field; ST(0) is empty on return.
void NFS_THISCALL UnpackScaledDirection(const void* segment, float* out);

}  // namespace nfs::math
