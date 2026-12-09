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
float FindParameterOfNearestPoint_65a6a0(void* self,
                                                      const float* point,
                                                      float tolerance) {
    return WithPrecision([&]<class Real>() -> float {
    float previous = CurveProjection(self, point, 0.0f);

    float carried = 0.0f;
    int index = 1;

    for (; index < At<int>(self, 0x04u); ++index) {
        float position[3];
        float tangent[3];
        ::nfs::math::SplitAndCurve_659db0(self, position,
                                      static_cast<float>(index));
        ::nfs::math::BendNativePath(self, tangent,
                                      static_cast<float>(index));

        position[0] = position[0] - point[0];
        position[1] = position[1] - point[1];
        position[2] = position[2] - point[2];

        // Rounded into the carrier, but multiplied against the previous dot
        // at eighty bits: the original's `fst` keeps the register stack.
        const Real dot = Wide<Real>(tangent[2]) * position[2] +
                                Wide<Real>(tangent[1]) * position[1] +
                                Wide<Real>(position[0]) * tangent[0];
        carried = static_cast<float>(dot);

        if (previous * dot < 0.0f) {
            break;
        }
        previous = carried;
    }

    // Read again after the loop, as the original reads it, and not the value
    // the loop was bounded by.
    const int count = At<int>(self, 0x04u);

    if (index >= count) {
        if (!(previous < 0.0f)) {
            return 0.0f;
        }

        const int mode = At<int>(self, 0x08u);
        if (mode == 1) {
            return static_cast<float>(count);
        }
        if (mode == 0 || mode == 2) {
            return static_cast<float>(count - 1);
        }
        return 0.0f;
    }

    float low = static_cast<float>(index - 1);
    float high = static_cast<float>(index);
    float parameter = low;

    Real difference = previous;
    if (!(std::fabs(difference) > tolerance)) {
        return parameter;
    }

    for (int step = 0; step < 10; ++step) {
        parameter = (high + low) * 0.5f;

        float position[3];
        float tangent[3];
        ::nfs::math::SplitAndCurve_659db0(self, position, parameter);
        ::nfs::math::BendNativePath(self, tangent, parameter);

        position[0] = position[0] - point[0];
        position[1] = position[1] - point[1];
        position[2] = position[2] - point[2];

        difference = Real(tangent[2]) * position[2] + Real(tangent[1]) * position[1] +
                     Real(position[0]) * tangent[0];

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
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// FindParameterOfNearestPoint, zMisc.obj.

namespace nfs::math {
namespace {

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

// 0x0065A3E0 and 0x0065A370, the scalar each of the two bodies searches for a
// zero of. Both take the point on the stack and the curve parameter after it,
// and both answer on the register stack.
using ScalarFn = float NFS_THISCALL(void* self, const float* point,
                                    float parameter);

// 0x00659DB0 and 0x00659E70, the position and the tangent of the curve at a
// parameter. Each writes exactly three floats through its out pointer -- the
// three stores are in 0x00659CE0, which both of them reach.
using SampleFn = void NFS_THISCALL(void* self, float* out, float parameter);

}  // namespace

// 0x0065A6A0. Answers the curve parameter of the point on the curve nearest
// `point`, to within `tolerance`.
//
// The scalar searched here is the dot of the offset from the point to the
// curve with the curve's own tangent, which is zero exactly where the curve
// runs square to the point; the body works it out in place rather than through
// a helper, from the position at 0x00659DB0 and the tangent at 0x00659E70.
// Only the parameter zero goes through a helper, 0x0065A370.
//
// Two things separate it from 0x0065A470 above.
//
// The scan stops at the first segment whose ends disagree in sign instead of
// weighing every such segment against the point, so there is no midpoint and
// no distance here. Stopping is also what makes the carried scalar right: the
// loop stores the dot it just measured on every pass, so the value standing
// when it breaks is the dot at the far end of the bracket it broke on. The
// same slot is written wrong in 0x0065A470 for want of that store.
//
// With no segment found the answer is zero where the last dot did not fall
// below zero, and otherwise the sample count by mode 1, one less than it by
// modes 0 and 2, and zero by any other -- no one added, unlike the body above.
//
// The first tolerance test costs nothing here: the dot at the near end of the
// bracket is the one the scan already measured, so it is tested as it stands
// rather than measured again.
float NFS_THISCALL FindParameterOfNearestPoint_65a6a0(void* self,
                                                      const float* point,
                                                      float tolerance) {
    float previous = ::nfs::CodeAt<ScalarFn>(0x0065a370u)(self, point, 0.0f);

    float carried = 0.0f;
    int index = 1;

    for (; index < At<int>(self, 0x04u); ++index) {
        float position[3];
        float tangent[3];
        ::nfs::CodeAt<SampleFn>(0x00659db0u)(self, position,
                                      static_cast<float>(index));
        ::nfs::CodeAt<SampleFn>(0x00659e70u)(self, tangent,
                                      static_cast<float>(index));

        position[0] = position[0] - point[0];
        position[1] = position[1] - point[1];
        position[2] = position[2] - point[2];

        // Rounded into the carrier, but multiplied against the previous dot
        // at eighty bits: the original's `fst` keeps the register stack.
        const long double dot = Wide(tangent[2]) * position[2] +
                                Wide(tangent[1]) * position[1] +
                                Wide(position[0]) * tangent[0];
        carried = static_cast<float>(dot);

        if (previous * dot < 0.0f) {
            break;
        }
        previous = carried;
    }

    // Read again after the loop, as the original reads it, and not the value
    // the loop was bounded by.
    const int count = At<int>(self, 0x04u);

    if (index >= count) {
        if (!(previous < 0.0f)) {
            return 0.0f;
        }

        const int mode = At<int>(self, 0x08u);
        if (mode == 1) {
            return static_cast<float>(count);
        }
        if (mode == 0 || mode == 2) {
            return static_cast<float>(count - 1);
        }
        return 0.0f;
    }

    float low = static_cast<float>(index - 1);
    float high = static_cast<float>(index);
    float parameter = low;

    long double difference = previous;
    if (!(__builtin_fabsl(difference) > tolerance)) {
        return parameter;
    }

    for (int step = 0; step < 10; ++step) {
        parameter = (high + low) * 0.5f;

        float position[3];
        float tangent[3];
        ::nfs::CodeAt<SampleFn>(0x00659db0u)(self, position, parameter);
        ::nfs::CodeAt<SampleFn>(0x00659e70u)(self, tangent, parameter);

        position[0] = position[0] - point[0];
        position[1] = position[1] - point[1];
        position[2] = position[2] - point[2];

        difference = tangent[2] * position[2] + tangent[1] * position[1] +
                     position[0] * tangent[0];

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

NFS_BIND_CODE(0x0065a6a0, nfs::math::FindParameterOfNearestPoint_65a6a0);
NFS_DIAGNOSTIC_CODE(0x0065a6a0, nfs::math::FindParameterOfNearestPoint_65a6a0);

#endif
