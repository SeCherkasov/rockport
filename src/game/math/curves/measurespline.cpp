#if defined(__x86_64__)
#define NFS_CURVE_REAL Real
#else
#define NFS_CURVE_REAL ::nfs::math::Calculation
#endif
#include "game/math/calculation.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/vectors/vector_arithmetic.h"
#if defined(__x86_64__)
#define NFS_CURVE_EVALUATE ::nfs::math::EvaluateNativeSpline
#else
#define NFS_CURVE_EVALUATE ::nfs::CodeAt<void NFS_THISCALL(void*, void*, float, int)>(0x006497b0u)
#endif
#if defined(__x86_64__)
#define NFS_CURVE_DISTANCE ::nfs::math::CurveDistance
#else
#define NFS_CURVE_DISTANCE ::nfs::CodeAt<::nfs::math::Calculation(const void*, const void*)>(0x0045f340u)
#endif
#include "game/math/curves/spline_runtime_layout.h"
#include "game/math/calculation.h"
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL QuickSpline_FixupEndpoints(void* self);
}  // namespace nfs::math



// MeasureSpline, zMisc.obj.

namespace nfs::math {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline void Write(void* base, int offset, T value) {
    __builtin_memcpy(static_cast<unsigned char*>(base) + offset, &value,
                     sizeof value);
}

}  // namespace

// 0x00658300. thiscall, one stack argument, `ret 0x4`, no answer.
//
// It walks the control points of a spline -- the count is the word at +0x1E and
// the array at +0x24, sixteen bytes to the point -- and writes into the fourth
// word of each the running length of the curve up to it. The total lands at
// +0x14 and 0x00649380 is asked to finish the job.
//
// The byte at +0x18 is raised for the whole walk and lowered at the end: the
// evaluator at 0x006497B0 reads it.
//
// The parameter that ends the curve is the float at +0xC, except in mode 2 --
// the word at +0x4 -- where it is one less than the number of points. A point
// at or past it contributes nothing, and neither does an unordered comparison:
// the original's `fcomp` leaves that on the same branch.
//
// The length of one span is measured by sampling: the argument says how many
// pieces to cut it into, and each piece's straight-line length is added. The
// sampling parameter is `i + j/steps` built in that order, and the first sample
// of a span is the span's own start.
//
// The original also reads the point's first three words and writes them back
// unchanged before anything else -- the shape of a `Vector3` assigned to
// itself. Nothing observes it, and it is not reproduced.
void NFS_THISCALL MeasureSpline_658300(void* self, int steps) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> void {
#endif

    unsigned char* const object = static_cast<unsigned char*>(self);

    float total = 0.0f;

    const unsigned short count = Read<unsigned short>(object, 0x1e);
    if (count != 0) {
        int offset = 0;
        for (int index = 0; index < static_cast<int>(count); ++index) {
            unsigned char* const point =
                Read<unsigned char*>(object, QuickSplineField(0x24)) + offset;
            Write<float>(point, 0xc, total);

            const float here = static_cast<float>(index);
            Write<unsigned char>(object, 0x18, 1);

            const float limit =
                Read<int>(object, 4) == 2
                    ? static_cast<float>(static_cast<int>(count) - 1)
                    : Read<float>(object, 0xc);

            if (here < limit) {
                // 0x006497B0 writes four words (0x006497D8..0x006497E0);
                // a three-float local put the fourth on the saved ebx.
                float previous[4];
                NFS_CURVE_EVALUATE(self, previous, here, 0);

                if (steps >= 1) {
                    const float span = static_cast<float>(steps);
                    for (int piece = 1; piece <= steps; ++piece) {
                        const float at =
                            static_cast<NFS_CURVE_REAL>(piece) / span + here;
                        float current[4];
                        NFS_CURVE_EVALUATE(
                            self, current, at, 0);
                        // The distance stays wide across the call: the
                        // original adds it where it lies -- `fadd DWORD PTR
                        // [esp+0x18]` at 0x00658427 -- and narrows only the
                        // sum, with the `fstp` behind it.
                        total = static_cast<float>(
                            total +
                            NFS_CURVE_DISTANCE(current, previous));
                        previous[0] = current[0];
                        previous[1] = current[1];
                        previous[2] = current[2];
                    }
                }
            }

            offset += 0x10;
        }
    }

    Write<float>(object, 0x14, total);
    ::nfs::Named<void NFS_THISCALL(void*)>(&::nfs::math::QuickSpline_FixupEndpoints)(self);
    Write<unsigned char>(object, 0x18, 0);

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00658300, nfs::math::MeasureSpline_658300);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00658300, nfs::math::MeasureSpline_658300);
#endif
