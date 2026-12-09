#include "game/world/streaming/track_streaming_math.h"
#include "game/math/calculation.h"
#include "game/math/geometry/geometry_kernels.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/native_transcendentals.h"
#include "game/math/scalar/integer_conversion.h"
#include <cmath>

namespace nfs::math {
int ArcSine_45dd10(float);
}
namespace nfs::world {
namespace {
template <class Real> float Narrow(Real value) {
    volatile float rounded = static_cast<float>(value);
    return rounded;
}
template <class Real>
int Score(const float* sectionPosition, const void* boundary, const TrackStreamingMotion* motion,
          unsigned char alternate) {
    if (boundary == nullptr)
        return 0;
    const Real x = motion->velocity[0], y = motion->velocity[1];
    float length = Narrow(static_cast<Real>(::nfs::SquareRoot(x * x + y * y)));
    if (alternate != 0)
        length = 100.0f;
    else if (length < 1.0f)
        return 0;

    float midpoint[2];
    midpoint[0] = Narrow(Real(motion->velocity[0]) + motion->position[0]);
    midpoint[1] = Narrow(Real(motion->velocity[1]) + motion->position[1]);
    const auto* shape = static_cast<const unsigned char*>(boundary);
    const float reach = math::geometry::OutlineDistance(
        reinterpret_cast<const float*>(shape + 0x0c), reinterpret_cast<const float*>(shape + 0x14),
        reinterpret_cast<const signed char*>(shape + 0x0a), shape + 0x24, midpoint, true, 999.0f);
    float along[2];
    math::NormalisePlanar(along, alternate != 0 ? motion->alternateAxis : motion->velocity);
    float difference[2];
    difference[0] = Narrow(Real(sectionPosition[0]) - midpoint[0]);
    difference[1] = Narrow(Real(sectionPosition[1]) - midpoint[1]);
    float toSection[2];
    math::NormalisePlanar(toSection, difference);
    const float cosine = Narrow(Real(along[1]) * toSection[1] + Real(toSection[0]) * along[0]);
    const Real scaled = Real(length) * 0.01666666753590107f;
    length = scaled < 1.0f ? Narrow(scaled) : 1.0f;
    const int arc = math::ArcSine_45dd10(cosine);
    const unsigned turned = static_cast<unsigned short>(0x4000u - static_cast<unsigned>(arc));
    const Real wideDegrees = Real(static_cast<int>(turned)) * 0.0054931640625f;
    volatile float degree = Narrow(wideDegrees);
    Real clamped;
    if (!(wideDegrees > 20.0f))
        clamped = 20.0f;
    else {
        const float rounded = degree;
        clamped = !(90.0f < rounded) ? rounded : 90.0f;
    }
    Real weight = (90.0f - clamped) * 0.014285714365541935f;
    weight = weight * length * 0.6699999570846558f;
    weight = 1.0f - weight;
    weight = weight * reach * 0.013333333656191826f;
    const int result = math::IntegerConversion::ToInt32(weight);
    return result <= 0 ? 0 : result > 2 ? 2 : result;
}
} // namespace
int ScoreStreamingMotion(const float* sectionPosition, const void* boundary,
                         const TrackStreamingMotion* motion, unsigned char alternate) {
    return math::WithPrecision(
        [&]<class Real>() -> int { return Score<Real>(sectionPosition, boundary, motion, alternate); });
}
} // namespace nfs::world
