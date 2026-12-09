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
#define NFS_CURVE_EVALUATE ::nfs::CodeAt<EvaluateFn>(0x006497b0u)
#endif
#if defined(__x86_64__)
#define NFS_CURVE_WRAP ::nfs::math::CurveWrap
#else
#define NFS_CURVE_WRAP ::nfs::CodeAt<WrapFn>(0x0045dac0u)
#endif
#if defined(__x86_64__)
#define NFS_CURVE_kBackOff kBackOffValue
#else
#define NFS_CURVE_kBackOff Global<const float>(NFS_LOCATION_ADDRESS(kBackOff))
#endif
#if defined(__x86_64__)
#define NFS_CURVE_kTopSlack kTopSlackValue
#else
#define NFS_CURVE_kTopSlack Global<const float>(NFS_LOCATION_ADDRESS(kTopSlack))
#endif
#if defined(__x86_64__)
#define NFS_CURVE_kZero kZeroValue
#else
#define NFS_CURVE_kZero Global<const float>(NFS_LOCATION_ADDRESS(kZero))
#endif
#include <cstdint>
#include "game/math/calculation.h"
#include "game/math/native_transcendentals.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/shared_numeric_constants.h"
#endif
#if !defined(__x86_64__)
#include "core/hook.h"
#endif
#include "core/original.h"
#if !defined(__x86_64__)
#include "core/original_data/shared/objects.h"
#endif

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NFS_THISCALL QuickSpline_FixupEndpoints(void* self);
}  // namespace nfs::math



// FindPositionOnCurve, zMisc.obj.

namespace nfs::math {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
T& Global(std::uintptr_t address) {
    return *reinterpret_cast<T*>(address);
}

// The constants, all read from where the original reads them: zero, the floor
// the mode-one clamp keeps away from the top end, and the factor the step
// limit is cut by when the search overshoots.
#if defined(__x86_64__)
constexpr float kZeroValue = 0.0f;
#else
constexpr auto kZero = NFS_DATA_LOCATION(sharedFloatZero);
#endif
#if defined(__x86_64__)
constexpr float kTopSlackValue = 1e-7f;
#else
constexpr auto kTopSlack = NFS_DATA_LOCATION(rdata_008A87A8);
#endif   // 1e-7f
#if defined(__x86_64__)
constexpr float kBackOffValue = 0.5f;
#else
constexpr auto kBackOff = NFS_DATA_LOCATION(sharedGeneralHalf);
#endif    // 0.5f

// The object: a dirty flag at +0x18, the point count at +0x1E, the wrap mode
// at +0x04, and the two bounds the mode uses at +0x0C and +0x10.
constexpr unsigned kDirtyAt = 0x18u;
constexpr unsigned kCountAt = 0x1eu;
constexpr unsigned kModeAt = 0x4u;
constexpr unsigned kSpanAt = 0xcu;
constexpr unsigned kFloorAt = 0x10u;

// How many turns the search is given, and the two ways of asking the curve for
// something: 0 for the position, 1 for the tangent.
constexpr int kMaxTurns = 0x3e6;
constexpr int kWantPosition = 0;
constexpr int kWantTangent = 1;

}  // namespace

// 0x00649380 -- rebuild whatever the dirty flag stands for. This in ecx,
// nothing on the stack, bare `ret`.
using RebuildFn = void NFS_THISCALL(void* self);

// 0x006497B0 -- evaluate the curve. This in ecx, `ret 0xC`: where to put the
// four-word answer, the position along the curve, and which of the two things
// is wanted.
using EvaluateFn = void NFS_THISCALL(void* self, void* answer, float position,
                                     int what);

// 0x0045DAC0 -- the remainder of a division that keeps the sign of the
// dividend and takes the divisor's magnitude. Cdecl, bare `ret`.
using WrapFn = float(float value, float period);

// ---------------------------------------------------------------------------
// 0x00657E00 -- walk along the curve until the point under the caller's target
// is found, and answer where along it that is.
//
// The search is a secant iteration on one number: the signed distance from the
// evaluated point to the target, measured along the curve's own tangent. Each
// turn asks the curve twice -- once for the point and once for the tangent at
// the same position -- projects the target onto the unit tangent, and steps by
// the projection divided by the slope the two previous turns imply. The very
// first turn has no previous distance, so it divides by the tangent's length
// instead, which is the plain Newton step.
//
// Three things end it. A tangent of exactly zero length answers the position
// as it stands. A projection whose magnitude has fallen under the caller's
// tolerance answers it too -- that is the converged exit and the only one that
// means anything. So does a secant slope of exactly zero.
//
// Otherwise the step is clamped to a running limit, one at the start, and the
// limit is halved every time the step changes sign against the last one --
// which is what keeps a secant from walking away. Nine hundred ninety-eight
// turns are allowed; running out of them answers wherever the walk had got to.
//
// The mode at +0x04 says what to do with the new position. Mode zero wraps it
// into the span at +0x0C through 0x0045DAC0; mode one clamps it into the range
// between +0x10 and the span less a tenth of a millionth; anything else takes
// it as it is.
//
// The comparisons are transcribed by their flag masks rather than by what they
// look like. The two equality tests -- against zero -- are `test ah,0x44` and
// answer false for a NaN; the clamps are the one-sided forms, which keep the
// value they already have when a NaN turns up rather than replacing it.
//
// A count of zero at +0x1E answers zero without asking anything.
//
// thiscall, `ret 0x10`: the target point, the position to start at, the
// tolerance, and a fourth argument nothing reads. The answer is a float.
// ---------------------------------------------------------------------------

float NFS_THISCALL FindPositionOnCurve_657e00(void* self, const float* target,
                                              float start, float tolerance,
                                              unsigned /*unused*/) {
#if defined(__x86_64__)
    return WithPrecision([&]<class Real>() -> float {
#endif

    if (At<unsigned char>(self, kDirtyAt) != 0) {
        ::nfs::Named<RebuildFn>(&::nfs::math::QuickSpline_FixupEndpoints)(self);
        At<unsigned char>(self, kDirtyAt) = 0;
    }

    if (At<unsigned short>(self, kCountAt) == 0) {
        return NFS_CURVE_kZero;
    }

    float position = start;
    float limit = 1.0f;
    float previousStep = 0.0f;
    float previousDistance = 0.0f;
    float distance = 0.0f;

    for (int turn = kMaxTurns; turn != 0; --turn) {
        float sample[4];
        NFS_CURVE_EVALUATE(self, sample, position,
                                               kWantPosition);
        const float pointX = sample[0];
        const float pointY = sample[1];
        const float pointZ = sample[2];

        float tangent[4];
        NFS_CURVE_EVALUATE(self, tangent, position,
                                               kWantTangent);

        // The tangent's length, the projection and the step all stay eighty
        // bits wide in the original: the only places it rounds to a float are
        // the four slots it actually writes -- the distance, the clamped step,
        // the moved position and the answer. Written the same way here, with
        // `NFS_CURVE_REAL` for what stays on the register stack.
        const NFS_CURVE_REAL length = ::nfs::SquareRoot(
            static_cast<NFS_CURVE_REAL>(tangent[2]) * tangent[2] +
            static_cast<NFS_CURVE_REAL>(tangent[1]) * tangent[1] +
            static_cast<NFS_CURVE_REAL>(tangent[0]) * tangent[0]);
        if (length == NFS_CURVE_kZero) {
            return position;
        }

        const NFS_CURVE_REAL along =
            ((static_cast<NFS_CURVE_REAL>(target[2]) - pointZ) * tangent[2] +
             (static_cast<NFS_CURVE_REAL>(target[1]) - pointY) * tangent[1]) +
            (static_cast<NFS_CURVE_REAL>(target[0]) - pointX) * tangent[0];
        const NFS_CURVE_REAL projected = along / length;
        distance = static_cast<float>(projected);
        if (__builtin_fabs(projected) < tolerance) {
            return position;
        }

        // The slope the last two turns imply, or the tangent's length on the
        // first turn, when there is no last step to divide by.
        NFS_CURVE_REAL slope;
        if (previousStep == NFS_CURVE_kZero) {
            slope = length;
        } else {
            slope = -((static_cast<NFS_CURVE_REAL>(distance) - previousDistance) /
                      previousStep);
            if (slope == NFS_CURVE_kZero) {
                return position;
            }
        }

        const NFS_CURVE_REAL stepped = static_cast<NFS_CURVE_REAL>(distance) / slope;
        const float lowLimit = -limit;
        NFS_CURVE_REAL held =
            (stepped > lowLimit) ? stepped : static_cast<NFS_CURVE_REAL>(lowLimit);
        float clamped;
        if (limit < held) {
            clamped = limit;
        } else {
            clamped = static_cast<float>(held);
        }

        const NFS_CURVE_REAL moved =
            static_cast<NFS_CURVE_REAL>(clamped) + position;
        const int mode = At<int>(self, kModeAt);
        if (mode == 0) {
            position = NFS_CURVE_WRAP(
                static_cast<float>(moved), At<float>(self, kSpanAt));
        } else if (mode == 1) {
            const float top =
                At<float>(self, kSpanAt) - NFS_CURVE_kTopSlack;
            NFS_CURVE_REAL kept = moved;
            if (!(kept > At<float>(self, kFloorAt))) {
                kept = At<float>(self, kFloorAt);
            }
            if (top < kept) {
                kept = top;
            }
            position = static_cast<float>(kept);
        } else {
            position = static_cast<float>(moved);
        }

        if (clamped * previousStep < NFS_CURVE_kZero) {
            limit = limit * NFS_CURVE_kBackOff;
        }

        previousStep = clamped;
        previousDistance = distance;
    }

    return position;

#if defined(__x86_64__)
    });
#endif
}

}  // namespace nfs::math

#if !defined(__x86_64__)
NFS_BIND_CODE(0x00657e00, nfs::math::FindPositionOnCurve_657e00);
#endif
#if !defined(__x86_64__)
NFS_DIAGNOSTIC_CODE(0x00657e00, nfs::math::FindPositionOnCurve_657e00);
#endif
