#include "game/world/weather/track_boundary.h"
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/precision_arithmetic.h"
#include <bit>
#include <cmath>
#include <emmintrin.h>

namespace nfs::world {
namespace {
using Word = unsigned __attribute__((may_alias));
const volatile TrackBoundaryPoint& Point(const TrackBoundaryView& view, unsigned index) {
    return view.points[index];
}
void PublishEnd(float* output, const volatile TrackBoundaryPoint& point) {
    const unsigned y = *reinterpret_cast<const volatile Word*>(&point.y);
    const unsigned x = *reinterpret_cast<const volatile Word*>(&point.x);
    const __m128 loaded = _mm_castsi128_ps(_mm_cvtsi32_si128(y));
    const unsigned quietY = unsigned(_mm_cvtsi128_si32(_mm_castps_si128(
        _mm_cvtsd_ss(_mm_setzero_ps(), _mm_cvtss_sd(_mm_setzero_pd(), loaded)))));
    // Both edges publish Y through FLD/FSTP, then raw X; reload the next edge
    // only after these stores so outputs can borrow the polygon's own points.
    reinterpret_cast<volatile Word*>(output)[1] = quietY;
    reinterpret_cast<volatile Word*>(output)[0] = x;
}
template<class Real> math::Calculation R(math::Calculation value) {
    return math::RoundCalculation<Real>(value);
}
float F(math::Calculation value) { return math::StoreCalculation32(value); }
}
math::Calculation GetTrackSegmentNextTo(const TrackBoundaryView& view,
    const float* point, float* firstEnd, float* secondEnd) {
    return math::WithPrecision([&]<class Real>() -> math::Calculation {
        const unsigned count = unsigned(view.points.size());
        if (count == 0) return -1.0;
        int nearestFirst = -1, nearestSecond = -1;
        float nearest = 99999.0f; // 72334F immediate 0x47c34f80.
        for (unsigned index = 0; index < count; ++index) {
            const unsigned next = (index + 1) % count;
            const auto& from = Point(view, index);
            const auto& to = Point(view, next);
            const float towardsX = F(R<Real>(math::Calculation(from.x) - point[0]));
            const float towardsY = F(R<Real>(math::Calculation(from.y) - point[1]));
            float perpendicular[2];
            perpendicular[1] = F(-R<Real>(math::Calculation(to.x) - from.x));
            perpendicular[0] = F(R<Real>(math::Calculation(to.y) - from.y));
            math::NormalisePlanar(perpendicular, perpendicular);
            const auto yProduct = R<Real>(math::Calculation(perpendicular[1]) * towardsY);
            const auto xProduct = R<Real>(math::Calculation(towardsX) * perpendicular[0]);
            const auto distance = R<Real>(yProduct + xProduct);
            // 8B2A40/8910C4 are read-only -1.1/+1.1 binary32 operands.
            const auto behind = R<Real>(math::Calculation(std::bit_cast<float>(0xbf8ccccdu)) * distance);
            const float aheadX = F(R<Real>(math::Calculation(perpendicular[0]) * behind));
            const float aheadY = F(R<Real>(math::Calculation(perpendicular[1]) * behind));
            float ahead[2]{F(R<Real>(math::Calculation(aheadX) + point[0])),
                           F(R<Real>(math::Calculation(aheadY) + point[1]))};
            const auto beyond = R<Real>(math::Calculation(std::bit_cast<float>(0x3f8ccccdu)) * distance);
            const float backX = F(R<Real>(math::Calculation(perpendicular[0]) * beyond));
            const float backY = F(R<Real>(math::Calculation(perpendicular[1]) * beyond));
            float back[2]{F(R<Real>(math::Calculation(backX) + point[0])),
                          F(R<Real>(math::Calculation(backY) + point[1]))};
            const auto magnitude = std::fabs(distance);
            const float storedMagnitude = F(magnitude);
            if (magnitude < nearest &&
                (math::PointInsideRingOnStack(ahead, view.points.data(), int(count)) ||
                 math::PointInsideRingOnStack(back, view.points.data(), int(count)))) {
                nearest = storedMagnitude;
                nearestFirst = int(index); nearestSecond = int(next);
            }
        }
        if (nearestFirst < 0 || nearestSecond < 0) return -1.0;
        PublishEnd(firstEnd, Point(view, unsigned(nearestFirst)));
        PublishEnd(secondEnd, Point(view, unsigned(nearestSecond)));
        return nearest;
    });
}
void MostParallelTrackEdge(const TrackBoundaryView& view, const float* firstEnd,
    const float* secondEnd, float* outFirst, float* outSecond) {
    math::WithPrecision([&]<class Real>() {
        const unsigned count = unsigned(view.points.size());
        float segment[2]{F(R<Real>(math::Calculation(firstEnd[0]) - secondEnd[0])),
                         F(R<Real>(math::Calculation(firstEnd[1]) - secondEnd[1]))};
        math::NormalisePlanar(segment, segment);
        float best = 0;
        unsigned bestEdge = 0;
        for (unsigned edge = 0; edge < count; ++edge) {
            const auto& from = Point(view, edge);
            const auto& to = Point(view, (edge + 1) % count);
            if (from.x == firstEnd[0] && from.y == firstEnd[1] &&
                to.x == secondEnd[0] && to.y == secondEnd[1]) continue;
            if (from.x == secondEnd[0] && from.y == secondEnd[1] &&
                to.x == firstEnd[0] && to.y == firstEnd[1]) continue;
            const auto y = R<Real>(math::Calculation(from.y) - to.y);
            float along[2];
            along[0] = F(R<Real>(math::Calculation(from.x) - to.x));
            along[1] = F(y);
            math::NormalisePlanar(along, along);
            const auto yProduct = R<Real>(math::Calculation(along[1]) * segment[1]);
            const auto xProduct = R<Real>(math::Calculation(along[0]) * segment[0]);
            const auto dot = std::fabs(R<Real>(yProduct + xProduct));
            if (dot > best) { best = F(dot); bestEdge = edge; }
        }
        // The original requires a nonempty polygon (IDIV by zero otherwise).
        PublishEnd(outFirst, Point(view, bestEdge % count));
        PublishEnd(outSecond, Point(view, (bestEdge + 1) % count));
    });
}
} // namespace nfs::world
