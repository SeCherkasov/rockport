#include "game/math/curves/curve_operands.h"
#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/vectors/vector_arithmetic.h"
#if defined(__x86_64__)
#define NFS_CURVE_MULTIPLY_ADD ::nfs::math::MultiplyAdd4Through
#else
#define NFS_CURVE_MULTIPLY_ADD ::nfs::CodeAt<MultiplyAddFn>(kMultiplyAdd)
#endif
#include <cstdint>
#include "game/math/calculation.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#include "game/math/curves/quickspline.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

// QuickSpline_FixupEndpoints, zMain.obj.

namespace nfs::math {
namespace {

template <class T>
T& Global(std::uintptr_t address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0045F680: `void MultiplyAdd4Through(float* out, const float* base,
//                                       const float* delta, float scale)`,
// cdecl, plain `ret`: four floats of `out` become `base[i] + delta[i]*scale`.
using MultiplyAddFn = void(float* out, const float* base, const float* delta,
                           float scale);
constexpr unsigned kMultiplyAdd = 0x0045f680u;

}  // namespace

// 0x00649380: `void LaySpineEndPoints(Spline* self)`
//
// thiscall, plain `ret`. Four callers, and not one of them reads eax after the
// call, so the body answers nothing.
//
// A spline here is an array of four-float points at +0x24 with its length in
// the sixteen-bit field at +0x1E, and the array has room for one point before
// its first and one or two after its last. Those are phantoms: the curve needs
// a point on either side of the segment it is drawing, and what stands there
// is decided by the mode at +0x04.
//
//   0 -- closed. The array wraps: the phantom before the first is a copy of
//        the last, and the two after the last are copies of the first and the
//        second.
//   1 -- mirrored. The phantom on each side is a copy of the point beside it.
//   2 -- extrapolated. Each phantom continues the straight line through the
//        two points nearest it, which is 0x0045F680 with a scale of -1 at the
//        head and +1 at the tail.
//
// Anything else leaves the array alone, and so does a length of nought.
//
// The fourth component of a point is not a coordinate: the field at +0x14 of
// the spline says how far the parameter runs, and where it is not nought the
// phantoms' fourth components are carried past the ends by it rather than
// copied. That is the second half of modes 0 and 1 below, and the comparison
// that guards it is `!=`, which is why a NaN there does the carrying.
//
// The copying is written as it happens rather than as it reads. The original
// takes every word of a group into registers before it stores any of the
// group, and that is not decoration: with a length of one the phantom after
// the last overlaps the point the next group reads, so the order decides the
// answer. The locals below are those registers.
void NFS_THISCALL QuickSpline_FixupEndpoints(void* self) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    auto* const quickspline = static_cast<::nfs::math::QuickSpline*>(self);
    const unsigned count = quickspline->field_1e;
    if (count == 0) {
        return;
    }

    float* const points = quickspline->field_24;
    const int mode = quickspline->field_4;
    const int length = static_cast<int>(count);

    float* const before = points - 4;
    float* const last = points + (length - 1) * 4;
    float* const after = points + length * 4;

    if (mode == 2) {
        const float head[4] = {
            points[4] - points[0],
            points[5] - points[1],
            points[6] - points[2],
            points[7] - points[3],
        };
        NFS_CURVE_MULTIPLY_ADD(before, points, head, -1.0f);

        const float* const second = points + (length - 2) * 4;
        const float tail[4] = {
            last[0] - second[0],
            last[1] - second[1],
            last[2] - second[2],
            last[3] - second[3],
        };
        NFS_CURVE_MULTIPLY_ADD(after, last, tail, 1.0f);
        return;
    }

    if (mode == 1) {
        const float firstY = points[1];
        const float firstW = points[3];
        const float firstZ = points[2];
        const float firstX = points[0];
        before[3] = firstW;
        before[1] = firstY;
        before[0] = firstX;
        before[2] = firstZ;

        const float lastW = last[3];
        const float lastY = last[1];
        const float lastZ = last[2];
        const float lastX = last[0];
        after[1] = lastY;
        after[0] = lastX;
        after[2] = lastZ;
        after[3] = lastW;

        const float span = quickspline->field_14;
        if (span != ::nfs::math::CurveOperands::Zero()) {
            before[3] = -points[7];
            after[3] = (static_cast<NFS_CURVE_REAL>(span) + span) - last[3];
        }
        return;
    }

    if (mode != 0) {
        return;
    }

    const float lastW = last[3];
    const float lastY = last[1];
    const float lastZ = last[2];
    const float lastX = last[0];
    before[1] = lastY;
    before[0] = lastX;
    before[2] = lastZ;
    before[3] = lastW;

    const float firstY = points[1];
    const float firstW = points[3];
    const float firstZ = points[2];
    const float firstX = points[0];
    after[1] = firstY;
    after[0] = firstX;
    after[2] = firstZ;
    after[3] = firstW;

    const float secondY = points[5];
    const float secondW = points[7];
    const float secondZ = points[6];
    const float secondX = points[4];
    after[5] = secondY;
    after[4] = secondX;
    after[6] = secondZ;
    after[7] = secondW;

    const float span = quickspline->field_14;
    if (span != ::nfs::math::CurveOperands::Zero()) {
        before[3] = static_cast<NFS_CURVE_REAL>(last[3]) - span;
        after[3] = static_cast<NFS_CURVE_REAL>(span) + points[3];
        after[7] = static_cast<NFS_CURVE_REAL>(points[7]) + span;
    }

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00649380, nfs::math::QuickSpline_FixupEndpoints);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00649380, nfs::math::QuickSpline_FixupEndpoints);
#endif
