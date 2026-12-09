#pragma once

#include "game/math/curves/u_spline.h"

#include "core/original.h"

namespace nfs::attrib {

// 0x005D2D50: ECX=spline, one float stack word, ret 0x4.
// ST0 is the wide signed curvature quotient or the capped float constant.
long double NFS_THISCALL Curvature_5d2d50(void* self, float parameter);

// 0x005D2E60: ECX=spline, one float stack word, ret 0x4.
// ST0 is the wide quotient; the capped branch loads a float constant.
long double NFS_THISCALL USpline_EvaluateCurvatureXZ(void* self, float parameter);

// 0x005D0BF0: ECX=spline, four row pointers, ret 0x10; no floating result.
// Copies three raw words per row, including crossed third/fourth rows.
void NFS_THISCALL StoreFourRows_5d0bf0(
    void* self, const unsigned* first, const unsigned* second,
    const unsigned* third, const unsigned* fourth);


using USpline = ::nfs::math::USpline;

}  // namespace nfs::attrib

namespace nfs::memory {

// 0x005D0C70 / 0x005D2D30: ECX=spline, float word and output on stack,
// ret 0x8. Both write FOUR floats; callers consume no scalar result.
void NFS_THISCALL USpline_EvaluateSpline(void* self, float parameter,
                                       float* result);
void NFS_THISCALL USpline_EvaluateTangent(void* self, float parameter,
                                        float* result);

}  // namespace nfs::memory
