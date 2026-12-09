#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
int SegmentWithinRadius_6ed600(const float* origin, const float* direction, const float* query, float radius, float* nearest);
}  // namespace nfs::math



// SquashedSegmentWithinRadius, zSim.obj.

// World bodies taken from the x87 queue of round 85 %.

namespace nfs::world {
namespace {
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x006ED9D0, 183 bytes. The segment-within-radius test (0x006ED600,
// cdecl, five words) done in a space squashed vertically by the fifth
// argument. inv = 0x0089096C / squash is rounded (`fstp` at 0x006ED9E9);
// the direction is normalised into a local (0x0040FE20, cdecl, leaves the
// x87 stack empty) and its y, the origin's y and the query's y are each
// multiplied by inv and rounded. When the test answers non-zero the
// nearest point's y is brought back: (y - squashed query y) * squash,
// stored by `fst` and kept wide, plus the query's own y, rounded. The
// test's eax is left as the answer. cdecl, `ret`.
int SquashedSegmentWithinRadius_6ed9d0(const float* origin,
                                       const float* direction,
                                       const float* query, float radius,
                                       float squash, float* nearest) {
    using NormaliseFn = float*(const float* source, float* target);
    using TestFn = int(const float* origin, const float* direction,
                       const float* query, float radius, float* nearest);

    volatile float inv = static_cast<float>(
        static_cast<long double>(Global<const float>(NFS_AT(sharedUnitAndBaseInterface))) / squash);
    volatile float axis[3];
    ::nfs::Named<NormaliseFn>(&::nfs::math::NormaliseIntoGated)(direction,
                                            const_cast<float*>(axis));
    axis[1] = static_cast<float>(static_cast<long double>(axis[1]) * inv);
    volatile float from[3];
    from[0] = origin[0];
    from[1] = origin[1];
    from[2] = origin[2];
    from[1] = static_cast<float>(static_cast<long double>(from[1]) * inv);
    volatile float at[3];
    at[0] = query[0];
    at[1] = query[1];
    at[2] = query[2];
    at[1] = static_cast<float>(static_cast<long double>(at[1]) * inv);
    const int answer = ::nfs::Named<TestFn>(&::nfs::math::SegmentWithinRadius_6ed600)(
        const_cast<const float*>(from), const_cast<const float*>(axis),
        const_cast<const float*>(at), radius, nearest);
    if (answer != 0) {
        const long double back =
            (static_cast<long double>(nearest[1]) - at[1]) * squash;
        nearest[1] = static_cast<float>(back);
        nearest[1] = static_cast<float>(back + query[1]);
    }
    return answer;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x006ed9d0, nfs::world::SquashedSegmentWithinRadius_6ed9d0);
NFS_DIAGNOSTIC_CODE(0x006ed9d0, nfs::world::SquashedSegmentWithinRadius_6ed9d0);
