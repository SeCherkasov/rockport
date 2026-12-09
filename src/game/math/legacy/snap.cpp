#include "game/math/legacy/snap_grid.h"
#include "game/math/curves/native_curve_paths.h"
#if defined(__i386__)
#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/math/scalar/integer_conversion.h"
#include <cstdarg>
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



namespace nfs::math {

namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


}  // namespace

// 0x006548C0, 143 bytes. Snaps the count at `this` to a grid. The count
// times 0.00025 (0x00890984) over the scale is rounded into a slot
// (`fst` at 0x006548CF) and truncated wide (_ftol). The whole part, rounded
// into a second slot (`fst` at 0x006548E2), steps down by one (0x0089096C)
// when it lies strictly above the rounded quotient (mask 0x41 with `jne`
// at 0x006548EB; the lowered value is rounded again by `fst` at
// 0x006548F3 but kept wide). The wide whole part is kept when the rounded
// quotient minus the rounded whole part is below one half (0x008933D4) or
// unordered (mask 0x1 with `jne` at 0x00654909); otherwise the rounded
// whole part plus one is taken. That times the scale times 4000
// (0x00893718) is rounded into the argument slot (`fst` at 0x00654921) and
// truncated wide; the truncation grows by one when it lies below the
// rounded product (mask 0x5 with `jp` at 0x0065493B skips unless less),
// and comes back times 0.00025, wide. thiscall, one stack word, `ret 0x4`.
long double NFS_THISCALL Snap_6548c0(void* self, float scale) {
    return SnapGrid(*static_cast<int*>(self), scale);
}
// 0x0065A370, 99 bytes. The curve point at t (0x00659DB0) less `point`,
// dotted with the curve's derivative at t (0x00659E70), both thiscall,
// `ret 0x8`, into 16-byte locals of the aligned frame (+0x8 and +0x18).
// The sum is (d0*b0 + d2*b2) + d1*b1, all wide, and left in st(0) at
// `ret`: the answer is long double. t is passed on as its bits. Thiscall,
// two stack words (point E+4 as [ebp+0x8], t E+8 as [ebp+0xc]),
// `ret 0x8`.
long double NFS_THISCALL Project_65a370(void* self, const float* point,
                                        unsigned t) {
    using EvalFn = void NFS_THISCALL(void* self, float* out, unsigned t);
    float at[4];
    float along[4];
    ::nfs::CodeAt<EvalFn>(0x00659db0u)(self, at, t);
    ::nfs::CodeAt<EvalFn>(0x00659e70u)(self, along, t);
    const long double d0 = static_cast<long double>(at[0]) - point[0];
    const long double d1 = static_cast<long double>(at[1]) - point[1];
    const long double d2 = static_cast<long double>(at[2]) - point[2];
    return (d0 * along[0] + along[2] * d2) + along[1] * d1;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006548c0, nfs::math::Snap_6548c0);
NFS_DIAGNOSTIC_CODE(0x006548c0, nfs::math::Snap_6548c0);
NFS_BIND_CODE(0x0065a370, nfs::math::Project_65a370);
NFS_DIAGNOSTIC_CODE(0x0065a370, nfs::math::Project_65a370);

#else
namespace nfs::math {
Calculation Snap_6548c0(void* self, float scale) {
    return SnapGrid(*static_cast<int*>(self), scale);
}
Calculation Project_65a370(void* self, const float* point,
                                        unsigned t) {
    return WithPrecision([&]<class Real>() -> Calculation {

    float at[4];
    float along[4];
    SplitAndCurve_659db0(self, at, __builtin_bit_cast(float,t));
    BendNativePath(self, along, __builtin_bit_cast(float,t));
    const Real d0 = static_cast<Real>(at[0]) - point[0];
    const Real d1 = static_cast<Real>(at[1]) - point[1];
    const Real d2 = static_cast<Real>(at[2]) - point[2];
    return (d0 * along[0] + along[2] * d2) + along[1] * d1;
    });
}
}
#endif
