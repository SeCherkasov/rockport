#include "game/math/curves/native_curve_paths.h"
#include "game/math/vectors/vector_arithmetic.h"
#if defined(__x86_64__)
#define NFS_CURVE_POINT ::nfs::math::CurvePointRaw
#else
#define NFS_CURVE_POINT ::nfs::CodeAt<Sample65a3e0Fn>(0x00659db0u)
#endif
#if defined(__x86_64__)
#define NFS_CURVE_BEND ::nfs::math::CurveBendRaw
#else
#define NFS_CURVE_BEND ::nfs::CodeAt<Sample65a3e0Fn>(0x00659e70u)
#endif
#include "game/math/calculation.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormaliseThree(float* result, const float* source);
}  // namespace nfs::math



// How squarely a curve faces a point: the scalar 0x0065A470 (FindParameter-
// ForTarget, math/findparameterfortarget.cpp) searches for a zero of.

namespace nfs::math {
namespace {

// 0x00659DB0 and 0x00659E70: the curve's point and its bend at a parameter,
// three floats each (0x00659CE0 writes +0x0, +0x4 and +0x8). Thiscall, two
// stack words, `ret 0x8`. The parameter goes on as the word it came in
// (`push edi`), not through the register stack, hence its integer type.
using Sample65a3e0Fn = void NFS_THISCALL(void* self, float* out,
                                         unsigned parameter);

// 0x0045F490, bNormalize(destination, source). cdecl, two words.
using Normalize65a3e0Fn = void(float* destination, const float* source);

}  // namespace

// 0x0065A3E0, 140 bytes. The direction from `point` to the curve at
// `parameter`, each difference stored as a float in place (0x0065A416..
// 0x0065A42F), and the curve's bend there, both normalised, and their dot
// product: x*x, then z*z added, then y*y added, at full width, handed back on
// the register stack. The aligned frame (`and esp,-16`) only places the two
// vectors. Thiscall, two stack words, `ret 0x8`.
::nfs::math::Calculation NFS_THISCALL Facing_65a3e0(void* self, const float* point,
                                       unsigned parameter) {
    return WithPrecision([&]<class Real>() -> Calculation {
    float direction[3];
    float bend[3];
    NFS_CURVE_POINT(self, direction, parameter);
    NFS_CURVE_BEND(self, bend, parameter);
    direction[0] = direction[0] - point[0];
    direction[1] = direction[1] - point[1];
    direction[2] = direction[2] - point[2];
    ::nfs::Named<Normalize65a3e0Fn>(&::nfs::math::NormaliseThree)(direction, direction);
    ::nfs::Named<Normalize65a3e0Fn>(&::nfs::math::NormaliseThree)(bend, bend);
    return (static_cast<Real>(direction[0]) * bend[0] +
            static_cast<Real>(bend[2]) * direction[2]) +
           static_cast<Real>(bend[1]) * direction[1];
    });
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x0065a3e0, nfs::math::Facing_65a3e0);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x0065a3e0, nfs::math::Facing_65a3e0);
#endif
