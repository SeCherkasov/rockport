#include "game/math/calculation.h"
#include "game/math/curves/u_spline.h"
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif

namespace nfs::stl {
void* NFS_THISCALL Construct_5d5ed0(void* self) { return static_cast<math::USpline*>(self)->Initialize(); }
}
namespace nfs::attrib {
void NFS_THISCALL StoreFourRows_5d0bf0(void* self, const unsigned* first, const unsigned* second, const unsigned* third, const unsigned* fourth) {
    static_cast<math::USpline*>(self)->SetGeometry(first, second, third, fourth);
}
::nfs::math::Calculation NFS_THISCALL Curvature_5d2d50(void* self, float parameter) { return static_cast<math::USpline*>(self)->Curvature(__builtin_bit_cast(unsigned, parameter)); }
::nfs::math::Calculation NFS_THISCALL USpline_EvaluateCurvatureXZ(void* self, float parameter) { return static_cast<math::USpline*>(self)->CurvatureXZ(__builtin_bit_cast(unsigned, parameter)); }
}
namespace nfs::memory {
void NFS_THISCALL USpline_EvaluateSpline(void* self, float parameter, float* result) { static_cast<math::USpline*>(self)->Evaluate(__builtin_bit_cast(unsigned, parameter), result); }
void NFS_THISCALL USpline_EvaluateTangent(void* self, float parameter, float* result) { static_cast<math::USpline*>(self)->Tangent(__builtin_bit_cast(unsigned, parameter), result); }
// Keep the two existing physical template symbols for their native entries.
template<unsigned FirstBasis, unsigned SecondBasis>
void NFS_THISCALL EvalCubic(void* self, float parameter, float* result) {
    if constexpr(FirstBasis == 0x008a3200u) static_cast<math::USpline*>(self)->Derivative(__builtin_bit_cast(unsigned, parameter), result);
    else static_cast<math::USpline*>(self)->SecondDerivative(__builtin_bit_cast(unsigned, parameter), result);
}
}
#if !defined(__x86_64__)
NFS_BIND_CODE(0x005d5ed0, nfs::stl::Construct_5d5ed0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005d5ed0, nfs::stl::Construct_5d5ed0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x005d0bf0, nfs::attrib::StoreFourRows_5d0bf0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005d0bf0, nfs::attrib::StoreFourRows_5d0bf0);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x005d0c70, nfs::memory::USpline_EvaluateSpline);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005d0c70, nfs::memory::USpline_EvaluateSpline);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x005d0d10, nfs::memory::EvalCubic<0x008a3200u, 0x008a3240u>);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005d0d10, nfs::memory::EvalCubic<0x008a3200u, 0x008a3240u>);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x005d0d80, nfs::memory::EvalCubic<0x008a3280u, 0x008a32c0u>);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005d0d80, nfs::memory::EvalCubic<0x008a3280u, 0x008a32c0u>);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x005d2d30, nfs::memory::USpline_EvaluateTangent);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005d2d30, nfs::memory::USpline_EvaluateTangent);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x005d2d50, nfs::attrib::Curvature_5d2d50);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005d2d50, nfs::attrib::Curvature_5d2d50);
#endif
#if !defined(__x86_64__)
NFS_BIND_CODE(0x005d2e60, nfs::attrib::USpline_EvaluateCurvatureXZ);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x005d2e60, nfs::attrib::USpline_EvaluateCurvatureXZ);
#endif
