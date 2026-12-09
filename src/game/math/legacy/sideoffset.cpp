#include "game/math/calculation.h"
#include "game/math/curves/native_curve_paths.h"
#include "core/field.h"
#include "core/fill.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void CrossIntoFirst(float* result, const float* left, const float* right);
void NormaliseThree(float* result, const float* source);
float NFS_THISCALL FindPositionOnCurve_657e00(void*, const float*, float, float, unsigned);
}  // namespace nfs::math



// SideOffset, zMisc.obj.

namespace nfs::math {
// 0x00658050, 239 bytes. Signed sideways distance of `point` from the curve
// at `self`. Finds the curve position nearest the point (0x00657E00,
// thiscall, `ret 0x10`, rounded by `fstp` at 0x00658075), samples the
// curve there twice (0x006497B0, thiscall, `ret 0xC`: position with mode
// 0 into [esp+0x30], mode 1 into [esp+0x10]), crosses (0, 0, 1) with the
// second sample (0x0045F7C0) and normalises that in place (0x0045F490).
// The point minus the first sample is rounded per component (`fstp` at
// 0x006580AD, 0x006580C9, 0x006580E6); the dot product is formed z, y,
// then x and left wide. The found position is stored through `position`
// when that is not null. The coordinate words go on as words. Thiscall,
// five stack words, `ret 0x14`.
using FindFn658050 = Calculation NFS_THISCALL(void* self, const float* point,
                                              unsigned start,
                                              unsigned tolerance,
                                              unsigned extra);
using SampleFn658050 = void NFS_THISCALL(void* self, float* result,
                                         unsigned position, int mode);
using CrossFn658050 = void(float* result, const float* left,
                           const float* right);
using NormaliseFn658050 = void(float* result, const float* source);

Calculation NFS_THISCALL SideOffset_658050(void* self, const float* point,
                                           unsigned start,
                                           unsigned* position,
                                           unsigned tolerance,
                                           unsigned extra) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> Calculation {
    volatile float found = FindPositionOnCurve_657e00(
        self, point, __builtin_bit_cast(float, start),
        __builtin_bit_cast(float, tolerance), extra);
#else
    volatile float found = ::nfs::CodeAt<FindFn658050>(0x00657e00u)(
        self, point, start, tolerance, extra);
#endif
    const unsigned at = __builtin_bit_cast(unsigned, float(found));
    alignas(4) float first[4];
    alignas(4) float second[4];
#if defined(__x86_64__)
    SampleNativeSpline(self, first, at, 0);
    SampleNativeSpline(self, second, at, 1);
#else
    ::nfs::CodeAt<SampleFn658050>(0x006497b0u)(self, first, at, 0);
    ::nfs::CodeAt<SampleFn658050>(0x006497b0u)(self, second, at, 1);
#endif
    volatile float delta[3];
    delta[0] = point[0] - first[0];
    delta[1] = point[1] - first[1];
    delta[2] = point[2] - first[2];
    alignas(4) float up[3];
    up[0] = 0.0f;
    up[1] = 0.0f;
    StoreWord<unsigned>(up, 0x8, 0x3f800000u);
    alignas(4) float across[3];
    ::nfs::Named<CrossFn658050>(&::nfs::math::CrossIntoFirst)(across, up, second);
    ::nfs::Named<NormaliseFn658050>(&::nfs::math::NormaliseThree)(across, across);
#if defined(__x86_64__)
    const Real sum =
        static_cast<Real>(across[2]) * delta[2] +
        static_cast<Real>(across[1]) * delta[1] +
        static_cast<Real>(delta[0]) * across[0];
#else
    const long double sum =
        static_cast<long double>(across[2]) * delta[2] +
        static_cast<long double>(across[1]) * delta[1] +
        static_cast<long double>(delta[0]) * across[0];
#endif
    if (position != nullptr) {
        *position = at;
    }
    return sum;
#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00658050, nfs::math::SideOffset_658050);
NFS_DIAGNOSTIC_CODE(0x00658050, nfs::math::SideOffset_658050);
#endif
