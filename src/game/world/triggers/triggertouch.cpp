#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
bool NFS_THISCALL SegmentNotOpposed(const void* self, const float* pair);
void ClosestPointOnLine(const float* point, const void* line, float* result);
void InvertRigidTransformInPlace(void* matrix);
void NFS_THISCALL SpreadFrameFromObject(const void* self, void* result, unsigned char wanted, unsigned char drawnBack);
void Subtract4(const float* a, const float* b, float* result);
void TransformFourVector(const float* vector, const void* matrix, float* result);
}  // namespace nfs::math



// Touches, zWorld2.obj.

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}


// 0x00766990 -- thiscall on the trigger, `ret 0x4`, answer in al. Ours.
using Opposed770280Fn = bool NFS_THISCALL(const void* trigger,
                                          const float* segment);
// 0x006200F0 -- thiscall on the trigger, `ret 0xc`: its 4x4 frame. Ours.
using Frame770280Fn = void NFS_THISCALL(const void* trigger, void* matrix,
                                        unsigned char wanted,
                                        unsigned char drawnBack);
// 0x005C8CC0 -- cdecl: inverts a rigid 4x4 transform in place. Ours.
using Invert770280Fn = void(void* matrix);
// 0x004FA510 -- cdecl: four-vector through a 4x4, four floats out. Ours.
using Transform770280Fn = void(const float* vector, const void* matrix,
                               float* result);
// 0x004666E0 -- cdecl: a - b over four floats. Ours.
using Subtract770280Fn = void(const float* a, const float* b,
                              float* result);
// 0x00767990 / 0x007675C0 -- cdecl: closest point of the segment to the
// point, three floats out. Ours.
using Closest770280Fn = void(const float* point, const void* segment,
                             float* result);

long double Abs770280(long double value) {
    return __builtin_fabsl(value);
}

// The point lies strictly inside the trigger box: +-hx across, 0..h up,
// +-hz along. Mask 0x41/jne for the two "greater" tests, 0x5/jp and a
// final 0x5/jnp for the "less" ones, so a NaN fails every one.
bool Inside770280(const float* point, float hx, float h, float hz) {
    const float lowX = -hx;
    const float lowZ = -hz;
    return point[0] > lowX && point[0] < hx && point[1] > 0.0f &&
           point[1] < h && lowZ < point[2] && point[2] < hz;
}

// The crossing at parameter `t` hits the face: 0 <= t <= 1 (mask 0x41 with
// jp both), the height `y` within [0, h) and the side coordinate strictly
// within +-limit (mask 0x5 with jp).
bool Crossing770280(float t, long double y, long double side, float h,
                    float limit) {
    if (!(0.0f <= t) || !(t <= 1.0f)) {
        return false;
    }
    return 0.0L <= y && y < h && Abs770280(side) < limit;
}

// The segment against the box in the trigger's own frame: either end
// inside, then the two X faces, then the two Z faces.
bool CrossesBox770280(const void* trigger, const float* segment) {
    float matrix[16];
    ::nfs::Named<Frame770280Fn>(&::nfs::math::SpreadFrameFromObject)(trigger, matrix, 1, 1);
    ::nfs::Named<Invert770280Fn>(&::nfs::math::InvertRigidTransformInPlace)(matrix);
    float start[4];
    float end[4];
    ::nfs::Named<Transform770280Fn>(&::nfs::math::TransformFourVector)(segment, matrix, start);
    ::nfs::Named<Transform770280Fn>(&::nfs::math::TransformFourVector)(segment + 4, matrix,
                                                  end);
    float delta[4];
    ::nfs::Named<Subtract770280Fn>(&::nfs::math::Subtract4)(end, start, delta);
    void* const self = const_cast<void*>(trigger);
    const float h = At<float>(self, 0x14);
    // fstp at 0x007703D8 and 0x007703E5.
    volatile float halfXSlot =
        static_cast<long double>(At<float>(self, 0xc)) *
        NFS_OBJ(sharedGeneralHalf);
    volatile float halfZSlot =
        static_cast<long double>(At<float>(self, 0x2c)) *
        NFS_OBJ(sharedGeneralHalf);
    const float hx = halfXSlot;
    const float hz = halfZSlot;
    if (Inside770280(start, hx, h, hz) || Inside770280(end, hx, h, hz)) {
        return true;
    }
    if (Abs770280(delta[0]) > NFS_OBJ(sharedGeometryEpsilon)) {
        const long double inverse =
            static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / delta[0];
        // fstp at 0x007704DE.
        volatile float first =
            -((static_cast<long double>(start[0]) - hx) * inverse);
        const float t1 = first;
        if (Crossing770280(
                t1, static_cast<long double>(delta[1]) * t1 + start[1],
                static_cast<long double>(delta[2]) * t1 + start[2], h,
                hz)) {
            return true;
        }
        // fstp at 0x00770561.
        volatile float second =
            -((static_cast<long double>(start[0]) + hx) * inverse);
        const float t2 = second;
        if (Crossing770280(
                t2, static_cast<long double>(delta[1]) * t2 + start[1],
                static_cast<long double>(delta[2]) * t2 + start[2], h,
                hz)) {
            return true;
        }
    }
    if (!(Abs770280(delta[2]) > NFS_OBJ(sharedGeometryEpsilon))) {
        return false;
    }
    const long double inverse =
        static_cast<long double>(NFS_OBJ(sharedUnitAndBaseInterface, .unity)) / delta[2];
    // fstp at 0x00770605.
    volatile float first =
        -((static_cast<long double>(start[2]) - hz) * inverse);
    const float t1 = first;
    if (Crossing770280(
            t1, static_cast<long double>(t1) * delta[1] + start[1],
            static_cast<long double>(t1) * delta[0] + start[0], h, hx)) {
        return true;
    }
    // fstp at 0x00770688.
    volatile float second =
        -((static_cast<long double>(start[2]) + hz) * inverse);
    const float t2 = second;
    return Crossing770280(
        t2, static_cast<long double>(t2) * delta[1] + start[1],
        static_cast<long double>(t2) * delta[0] + start[0], h, hx);
}

// Kind 2: the closest point of the whole line lies within the trigger's
// radius, in three dimensions (mask 0x41 with jne).
bool NearLine770280(const float* centre, float radius,
                    const float* segment) {
    float closest[4];
    ::nfs::Named<Closest770280Fn>(&::nfs::math::ClosestPointOnLine)(centre, segment, closest);
    const long double ey = static_cast<long double>(closest[1]) - centre[1];
    const long double ez = static_cast<long double>(closest[2]) - centre[2];
    const long double ex = static_cast<long double>(closest[0]) - centre[0];
    return static_cast<long double>(radius) * radius >
           ex * ex + ez * ez + ey * ey;
}

// Kind 3: the closest point of the segment in the ground plane lies within
// the radius, and the segment's height there lies within the cylinder.
bool NearSegment770280(const void* trigger, const float* centre,
                       float radius, const float* segment) {
    float closest[4];
    ::nfs::CodeAt<Closest770280Fn>(0x007675c0u)(centre, segment, closest);
    const long double ez = static_cast<long double>(closest[2]) - centre[2];
    const long double ex = static_cast<long double>(closest[0]) - centre[0];
    if (!(static_cast<long double>(radius) * radius > ex * ex + ez * ez)) {
        return false;
    }
    void* const self = const_cast<void*>(trigger);
    const float bottom = centre[1];
    const long double rise =
        static_cast<long double>(segment[5]) - segment[1];
    if (Abs770280(rise) < NFS_OBJ(earlySharedFloat0p01)) {
        // Flat: mask 0x41 with jp, then mask 0x41 with jne.
        if (!(bottom <= segment[1])) {
            return false;
        }
        return static_cast<long double>(bottom) + At<float>(self, 0x14) >
               segment[1];
    }
    const long double run =
        static_cast<long double>(segment[4]) - segment[0];
    long double share;
    if (Abs770280(run) > NFS_OBJ(earlySharedFloat0p001)) {
        share = (static_cast<long double>(segment[0]) - closest[0]) / run;
    } else {
        share = (static_cast<long double>(segment[2]) - closest[2]) /
                (static_cast<long double>(segment[6]) - segment[2]);
    }
    const long double height = rise * -share + segment[1];
    // Mask 0x41 with jp twice: both ends of the span are inclusive.
    if (!(bottom <= height)) {
        return false;
    }
    return height <= static_cast<long double>(bottom) + At<float>(self, 0x14);
}

}  // namespace


// 0x00770280, 1571 bytes. Whether the segment `segment` (two points at +0
// and +0x10) touches the trigger `trigger` widened by `extra`: first the
// ground-plane distance of its midpoint against the radius at +0x3C plus
// `extra`, then an optional facing test (flag 0x80000), then by the kind in
// bits 4..7 of +0x10 -- 1 a box in the trigger's frame, 2 a sphere about the
// line, 3 a vertical cylinder. The centre's height is lowered by half the
// box height at +0x14. The kind-1 paths set al only, kinds 2 and 3 set all
// of eax; 0/1 in eax serves both. stdcall, three words, `ret 0xc`.
unsigned NFS_STDCALL Touches_770280(const float* segment, float extra,
                                    const void* trigger) {
    void* const self = const_cast<void*>(trigger);
    float centre[4];
    centre[0] = At<float>(self, 0x30);
    // fstp at 0x007702BA.
    volatile float heightSlot =
        At<float>(self, 0x34) - static_cast<long double>(
                                    At<float>(self, 0x14)) *
                                    NFS_OBJ(sharedFloatNegativeHalf);
    centre[1] = heightSlot;
    centre[2] = At<float>(self, 0x38);
    const float radius = At<float>(self, 0x3c);
    const long double reach = static_cast<long double>(radius) + extra;
    const long double midX = (static_cast<long double>(segment[0]) +
                              segment[4]) * NFS_OBJ(sharedGeneralHalf);
    const long double midZ = (static_cast<long double>(segment[2]) +
                              segment[6]) * NFS_OBJ(sharedGeneralHalf);
    // fstp at 0x007702F0.
    volatile float offsetSlot = centre[0] - midX;
    const float offsetX = offsetSlot;
    const long double offsetZ = centre[2] - midZ;
    if (!(reach * reach >
          offsetZ * offsetZ + static_cast<long double>(offsetX) * offsetX)) {
        return 0;
    }
    const unsigned flags = At<unsigned>(self, 0x10);
    if ((flags & 0x80000u) != 0 &&
        !::nfs::Named<Opposed770280Fn>(&::nfs::math::SegmentNotOpposed)(trigger, segment)) {
        return 0;
    }
    const unsigned kind = (flags >> 4) & 0xfu;
    if (kind == 3 || kind == 2) {
        centre[3] = 0.0f;
        if (kind == 2) {
            return NearLine770280(centre, radius, segment) ? 1u : 0u;
        }
        return NearSegment770280(trigger, centre, radius, segment) ? 1u
                                                                   : 0u;
    }
    if (kind != 1) {
        return 0;
    }
    // Mask 0x5 with jnp: a small `extra` (or a NaN) gives up.
    if (extra < NFS_OBJ(earlySharedFloat0p01)) {
        return 0;
    }
    return CrossesBox770280(trigger, segment) ? 1u : 0u;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x00770280, nfs::world::Touches_770280);
NFS_DIAGNOSTIC_CODE(0x00770280, nfs::world::Touches_770280);
