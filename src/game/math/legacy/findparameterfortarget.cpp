#if defined(__x86_64__)
#include "game/math/curves/curve_search.h"
#include "game/math/curves/native_curve_paths.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/camera/legacy/tcubic1d.h"
#include "core/field.h"
#include <cmath>
#include <cstring>
namespace nfs::math { namespace {
template<class T> T& At(void* p,unsigned offset){return *reinterpret_cast<T*>(static_cast<unsigned char*>(p)+offset);}
template<class Real> Real Wide(float value){return value;}
inline short& Stage(void* p,unsigned offset){return At<short>(p,offset);}
inline unsigned ReadWord(const void* p,unsigned offset){unsigned word;std::memcpy(&word,static_cast<const char*>(p)+offset,4);return word;}
inline Calculation CurveFacing(void* self,const float* point,float parameter){return Facing_65a3e0(self,point,__builtin_bit_cast(unsigned,parameter));}
inline Calculation CurveProjection(void* self,const float* point,float parameter){return Project_65a370(self,point,__builtin_bit_cast(unsigned,parameter));}
} // namespace
float FindParameterForTarget_65a470(void* self,
                                                 const float* point,
                                                 float target,
                                                 float tolerance) {
    return WithPrecision([&]<class Real>() -> float {
    float previous =
        CurveFacing(self, point, 0.0f) - target;

    int best = 0;
    float bestDistance = 0.0f;
    // Read only after the loop below has written it; the loop is what makes
    // `best` non-zero, and nothing else reaches the halving.
    float carried = previous;

    for (int index = 1; index < At<int>(self, 0x04u); ++index) {
        const float current =
            CurveFacing(
                self, point, static_cast<float>(index)) -
            target;

        if (previous * current < 0.0f) {
            unsigned char* const records = reinterpret_cast<unsigned char*>(static_cast<CubicPath*>(self)->points);
            const float* const opening = reinterpret_cast<const float*>(
                records + 0x10 * index - 0x10);
            const float* const closing =
                reinterpret_cast<const float*>(records + 0x10 * index);

            float midpoint[3];
            midpoint[0] = opening[0] * 0.5f;
            midpoint[1] = opening[1] * 0.5f;
            midpoint[2] = opening[2] * 0.5f;
            ::nfs::math::MultiplyAdd3IntoFirst(midpoint, midpoint, closing, 0.5f);

            const float distance =
                ::nfs::math::Distance3(point, midpoint);
            if (best == 0 || distance < bestDistance) {
                best = index;
                bestDistance = distance;
            }
        }

        previous = current;
        carried = current;
    }

    if (best == 0) {
        if (!(previous < 0.0f)) {
            return -1.0f;
        }

        const int mode = At<int>(self, 0x08u);
        if (mode == 1) {
            return static_cast<float>(At<int>(self, 0x04u)) + 1.0f;
        }
        if (mode == 0 || mode == 2) {
            return static_cast<float>(At<int>(self, 0x04u) - 1) + 1.0f;
        }
        return 0.0f + 1.0f;
    }

    float low = static_cast<float>(best - 1);
    float high = static_cast<float>(best);
    float parameter = low;

    Real difference =
        static_cast<Real>(
            CurveFacing(self, point, low)) -
        target;
    if (!(std::fabs(difference) > tolerance)) {
        return parameter;
    }

    for (int step = 0; step < 10; ++step) {
        parameter = (high + low) * 0.5f;
        difference = static_cast<Real>(CurveFacing(
                         self, point, parameter)) -
                     target;

        if (carried * difference < 0.0f) {
            low = parameter;
        } else {
            high = parameter;
            carried = static_cast<float>(difference);
        }

        if (!(std::fabs(difference) > tolerance)) {
            break;
        }
    }

    return parameter;
    });
}
} // namespace nfs::math
#else
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
float* MultiplyAdd3IntoFirst(float* result, const float* base, const float* direction, float amount);;
using MultiplyAdd3IntoFirstFn = float*(float* result, const float* base, const float* direction, float amount);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// FindParameterForTarget, zMisc.obj.

namespace nfs::math {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0065A3E0 and 0x0065A370, the scalar each of the two bodies searches for a
// zero of. Both take the point on the stack and the curve parameter after it,
// and both answer on the register stack.
using ScalarFn = float NFS_THISCALL(void* self, const float* point,
                                    float parameter);

// 0x0045F640, `destination = base + delta * scale`, three components. It reads
// the whole of both sources before it writes the first component of the
// answer, which is what lets 0x0065A470 call it with the destination and the
// base being one and the same buffer; that call is written below exactly as
// the original makes it.
using ScaleAddFn = float* (float* destination, const float* base,
                        const float* delta, float scale);

// 0x0045F340, the distance between two points.
using DistanceFn = float(const float* from, const float* to);

}  // namespace

// 0x0065A470. Answers the curve parameter at which the scalar 0x0065A3E0
// measures `target`, to within `tolerance`, or a stand-in when there is no
// such place.
//
// The object holds the number of samples at +0x04, a mode at +0x08 and an
// array of sixteen-byte records at +0x0C whose first three floats are a point.
//
// The scan walks the samples from one upward and marks every segment across
// which the scalar changes sign. When more than one does, the one kept is the
// segment whose midpoint lies nearest the point the caller asks about -- the
// midpoint being the two end points halved and added, which is why the helper
// at 0x0045F640 is handed the same buffer as its destination and as its base.
//
// With no segment marked the answer depends on the sign of the last scalar
// measured. A scalar that did not fall below zero answers the -1 at
// 0x00890DA8. One that did answers by mode: mode 1 gives the sample count plus
// one, modes 0 and 2 give one less than the count plus one, and any other mode
// gives one. Each of those is written as the original computes it, an integer
// widened and one added, and not folded.
//
// The halving carries the scalar at the far end of the bracket so that the
// sign of its product with the scalar at the middle says which half to keep.
// That carried value is the one thing in this body that is wrong, and it is
// reproduced: the original never sets it when it enters the halving, so the
// first step compares against whatever the scan loop left behind -- the scalar
// at the *last* sample, not the scalar at the end of the bracket that was
// chosen. The two agree only when the segment kept happened to be the last one
// scanned. The second step onward is right, because the else arm sets the
// carrier from the middle it just measured. Making it right here would change
// which half the first step keeps, and would put us out of step with the game.
float NFS_THISCALL FindParameterForTarget_65a470(void* self,
                                                 const float* point,
                                                 float target,
                                                 float tolerance) {
    float previous =
        ::nfs::CodeAt<ScalarFn>(0x0065a3e0u)(self, point, 0.0f) - target;

    int best = 0;
    float bestDistance = 0.0f;
    // Read only after the loop below has written it; the loop is what makes
    // `best` non-zero, and nothing else reaches the halving.
    float carried = previous;

    for (int index = 1; index < At<int>(self, 0x04u); ++index) {
        const float current =
            ::nfs::CodeAt<ScalarFn>(0x0065a3e0u)(
                self, point, static_cast<float>(index)) -
            target;

        if (previous * current < 0.0f) {
            unsigned char* const records = At<unsigned char*>(self, 0x0cu);
            const float* const opening = reinterpret_cast<const float*>(
                records + 0x10 * index - 0x10);
            const float* const closing =
                reinterpret_cast<const float*>(records + 0x10 * index);

            float midpoint[3];
            midpoint[0] = opening[0] * 0.5f;
            midpoint[1] = opening[1] * 0.5f;
            midpoint[2] = opening[2] * 0.5f;
            ::nfs::Named<::nfs::math::MultiplyAdd3IntoFirstFn>(&::nfs::math::MultiplyAdd3IntoFirst)(midpoint, midpoint, closing, 0.5f);

            const float distance =
                ::nfs::CodeAt<DistanceFn>(0x0045f340u)(point, midpoint);
            if (best == 0 || distance < bestDistance) {
                best = index;
                bestDistance = distance;
            }
        }

        previous = current;
        carried = current;
    }

    if (best == 0) {
        if (!(previous < 0.0f)) {
            return *reinterpret_cast<const float*>(NFS_AT(earlySharedFloatNegativeOne));
        }

        const int mode = At<int>(self, 0x08u);
        if (mode == 1) {
            return static_cast<float>(At<int>(self, 0x04u)) + 1.0f;
        }
        if (mode == 0 || mode == 2) {
            return static_cast<float>(At<int>(self, 0x04u) - 1) + 1.0f;
        }
        return 0.0f + 1.0f;
    }

    float low = static_cast<float>(best - 1);
    float high = static_cast<float>(best);
    float parameter = low;

    long double difference =
        static_cast<long double>(
            ::nfs::CodeAt<ScalarFn>(0x0065a3e0u)(self, point, low)) -
        target;
    if (!(__builtin_fabsl(difference) > tolerance)) {
        return parameter;
    }

    for (int step = 0; step < 10; ++step) {
        parameter = (high + low) * 0.5f;
        difference = static_cast<long double>(::nfs::CodeAt<ScalarFn>(0x0065a3e0u)(
                         self, point, parameter)) -
                     target;

        if (carried * difference < 0.0f) {
            low = parameter;
        } else {
            high = parameter;
            carried = static_cast<float>(difference);
        }

        if (!(__builtin_fabsl(difference) > tolerance)) {
            break;
        }
    }

    return parameter;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0065a470, nfs::math::FindParameterForTarget_65a470);
NFS_DIAGNOSTIC_CODE(0x0065a470, nfs::math::FindParameterForTarget_65a470);

#endif
