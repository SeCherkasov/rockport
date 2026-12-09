#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/world/roads/trackpathzone.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::math {
bool PointInsideRingOnStack(const void* point, const void* ring, int count);;
using PointInsideRingOnStackFn = bool(const void* point, const void* ring, int count);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void NormalisePlanar(float* result, const float* source);
}  // namespace nfs::math



// TrackPathZone_GetSegmentNextTo, zTrack.obj.

namespace nfs::world {
namespace {

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

}  // namespace

// ---------------------------------------------------------------------------
// 0x00723330 -- the edge of a closed polygon a point stands nearest to, and
// how far from it the point stands.
//
// The polygon is on `this`: a signed word at +0x40 counting the vertices and
// the vertices themselves at +0x44, two floats each. The first argument is the
// point; the second and third are where the two ends of the winning edge are
// written. The answer is the distance, or -1.0 (0x00890DA8) when there is no
// winning edge -- an empty polygon, or one no edge of which passes the test
// below.
//
// Every edge is measured the same way. The vector from the point to the first
// of its two vertices is one operand; the other is the edge turned a quarter
// turn -- (dy, -dx) -- and normalised, and their dot product is the signed
// distance from the point to the line the edge lies on. The smallest such
// distance by magnitude wins.
//
// The test that lets an edge compete at all is what makes this the boundary of
// the polygon rather than the nearest of its lines: the point is stepped 1.1
// times that distance along the perpendicular, once each way, and 0x004601B0
// is asked whether either of the two places it lands is inside the polygon. An
// edge whose line passes near the point but whose own span is elsewhere fails
// both, and an edge of a polygon the point is far outside of fails both as
// well. Note that 1.1 overshoots on purpose: a step of exactly the distance
// would land ON the line and leave the answer to the rounding.
//
// Two things here are the original's and are reproduced as they stand. The
// normalise at 0x0045F3C0 is called with one pointer for both its arguments --
// it reads the whole source before it writes anything, which is what makes
// that legal. And the running best starts at 99999.0, so a polygon whose
// nearest edge is farther than that still answers with that edge: the number
// is a ceiling on what can win, not a rejection.
//
// The vertex index is taken modulo the count on every use, including the
// second which is one past the first, which is what closes the polygon.
//
// `ret 0xC` and `this` in ecx: thiscall with three words of argument, and the
// answer stays on the register stack.
float NFS_THISCALL TrackPathZone_GetSegmentNextTo(void* self, const float* point,
                                              float* firstEnd,
                                              float* secondEnd) {
    auto* const trackPathZone = static_cast<::nfs::world::TrackPathZone*>(self);
    int nearestFirst = -1;
    int nearestSecond = -1;
    float nearest = 99999.0f;

    if (trackPathZone->field_40 <= 0) {
        return Constant(NFS_AT(earlySharedFloatNegativeOne));
    }

    int index = 0;
    do {
        const int count = trackPathZone->field_40;
        const int first = index % count;
        const float* const vertices = &trackPathZone->field_44;

        const float towardsX = vertices[first * 2 + 0] - point[0];
        const float towardsY = vertices[first * 2 + 1] - point[1];

        const int next = index + 1;
        const int second = next % count;

        float perpendicular[2];
        perpendicular[0] = vertices[second * 2 + 1] - vertices[first * 2 + 1];
        perpendicular[1] = -(vertices[second * 2 + 0] - vertices[first * 2 + 0]);
        ::nfs::Named<void(float*, const float*)>(&::nfs::math::NormalisePlanar)(perpendicular,
                                                              perpendicular);

        const float distance =
            perpendicular[1] * towardsY + towardsX * perpendicular[0];

        const float behind = Constant(NFS_AT(rdata_008B2A40)) * distance;
        float ahead[2];
        ahead[0] = perpendicular[0] * behind + point[0];
        ahead[1] = perpendicular[1] * behind + point[1];

        const float beyond = Constant(NFS_AT(sharedFloat1p1)) * distance;
        float back[2];
        back[0] = perpendicular[0] * beyond + point[0];
        back[1] = perpendicular[1] * beyond + point[1];

        // `fabs`, the instruction the original uses: a builtin here, not a
        // call, and it clears the sign bit rather than negating.
        const float magnitude = __builtin_fabsf(distance);
        if (magnitude < nearest) {
            using InsideFn = bool(const float*, const float*, int);
            if (::nfs::Named<::nfs::math::PointInsideRingOnStackFn>(&::nfs::math::PointInsideRingOnStack)(
                    ahead, vertices, trackPathZone->field_40) ||
                ::nfs::Named<::nfs::math::PointInsideRingOnStackFn>(&::nfs::math::PointInsideRingOnStack)(
                    back, vertices, trackPathZone->field_40)) {
                nearest = magnitude;
                nearestFirst = index % trackPathZone->field_40;
                nearestSecond = next % trackPathZone->field_40;
            }
        }

        index = next;
    } while (index < trackPathZone->field_40);

    if (nearestFirst == -1 || nearestSecond == -1) {
        return Constant(NFS_AT(earlySharedFloatNegativeOne));
    }

    const float* const vertices = &trackPathZone->field_44;
    firstEnd[0] = vertices[nearestFirst * 2 + 0];
    firstEnd[1] = vertices[nearestFirst * 2 + 1];
    secondEnd[0] = vertices[nearestSecond * 2 + 0];
    secondEnd[1] = vertices[nearestSecond * 2 + 1];
    return nearest;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00723330, nfs::world::TrackPathZone_GetSegmentNextTo);
NFS_DIAGNOSTIC_CODE(0x00723330, nfs::world::TrackPathZone_GetSegmentNextTo);
