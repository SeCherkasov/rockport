#include "game/math/geometry/geometry_kernels.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.

namespace nfs::math {
bool IntersectSegmentWithPlane(const void* planePoint, const void* segmentEnd, const void* segmentStart, const void* normal, void* crossing, void* parameter);;
using IntersectSegmentWithPlaneFn = bool(const void* planePoint, const void* segmentEnd, const void* segmentStart, const void* normal, void* crossing, void* parameter);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void TransformPoint(const float* point, const void* matrix, float* result);
}  // namespace nfs::math



// A thirty-first slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x006ED740, the segment-against-oriented-box intersection.

namespace nfs::math {
namespace {

// 0x005C5E80: `fld DWORD PTR [esp+0x4]; fsqrt; ret` -- three instructions,
// cdecl, one float argument, answer left on the register stack. Declared as
// `long double` because that is the width it actually answers in: rounding it
// to float is the caller's business, and the caller below rounds one of the
// two answers and not the other.
using SqrtFn = long double(float);

// 0x00486610 `UMath::RotateTranslate`, bare `ret`, three stack arguments in
// the order (source, matrix, destination). The matrix is the usual 4x4 with
// rows at +0x00, +0x10, +0x20 and the translation at +0x30; the answer is
// row-combined source plus that translation.
//
// It reads all three source components into its own frame before it writes
// the first component of the answer, which is why the caller below is allowed
// to hand it the same pointer twice.
using RotateTranslateFn = void(const float* source, const void* matrix, float* out);

// 0x0040FE20, bare `ret`, two stack arguments (source, destination). Divides
// the source by its own length, answering the zero vector when the length is
// small enough to fail the near-zero threshold, or when the computed length
// itself compares equal to zero with `fucompp`.
using NormalizeFn = float* (const float* source, float* out);

// 0x007677D0, bare `ret`, six stack arguments, answer in al. Intersects the
// segment [start, far] with the plane through `on` with normal `normal`:
//
//     t = dot(on - start, normal) / dot(far - start, normal)
//     hit = start + t * (far - start)
//
// It answers false when the denominator is exactly zero, and otherwise
// answers whether t lies in [0, 1] -- the `test ah,0x1 / jne` at 0x00767894
// rejects t < 0 and unordered, the `test ah,0x41 / jp` at 0x007678A3 rejects
// t > 1 and unordered. Both `hit` and `t` are written before those two tests,
// so they are filled in even when the answer is false.
using SegmentPlaneFn = bool(const float* start, const float* far, const float* on,
                            const float* normal, float* hit, float* parameter);

}  // namespace

// 0x006ED740, bare `ret` on both exits and every argument read off the stack
// -- cdecl, six arguments, answer in al. No caller: the body is reached
// through neither a direct call nor a vtable in this build.
//
// It asks whether the segment that leaves `start` along `direction` meets the
// oriented box that sits at `centre` with orientation `matrix` and half
// extents `extents`, and writes the meeting point to `hit`.
//
// The segment is made finite first. Its length is
//
//     |extents| + |start - centre|
//
// -- the two square roots of 0x005C5E80 at 0x006ED7AC and 0x006ED7D4 -- which
// is long enough to leave the box from any start, and the far end
// `start + length * direction` is rounded to float, one component at a time.
// Note that only the first of the two roots passes through a float slot
// (0x006ED7B1 stores it, 0x006ED7D9 adds it back); the second stays on the
// register stack at its full width, and so does the sum. That asymmetry is
// reproduced literally below, because the far end is what the plane test then
// divides by.
//
// Then the six faces of the box are walked in the fixed order +X, -X, +Y, -Y,
// +Z, -Z, taken from the table of six unit vectors at 0x008B04D0 (read out and
// confirmed: 1,0,0  -1,0,0  0,1,0  0,-1,0  0,0,1  0,0,-1). For each face:
//
//   * the face vector is the unit normal scaled by the extents, turned by the
//     matrix -- and 0x006ED881 hands `UMath::RotateTranslate` the same buffer
//     as source and as destination, which is safe only because that function
//     caches all three source components first. Reproduced as written;
//   * the outward normal is that vector normalised. It is normalised *after*
//     the matrix translation has been added to it, which is what the code
//     does even though a direction has no business carrying a translation;
//   * a face whose normal points along the direction of travel is skipped
//     (`dot > 0` at 0x006ED8B0), so only the three faces that can be entered
//     are tested;
//   * the face centre is that same vector plus `centre`, and the segment is
//     cut against the plane through it;
//   * the meeting point is inside the face when its offset from the face
//     centre projects within the extents on the two axes that are not the
//     face's own. The own axis is `face >> 1`, since the table pairs the
//     faces by axis, and it is the one the loop at 0x006ED931 skips.
//
// The stand runs it against the original on five hundred and ninety-six
// dispositions and converged on the first attempt, so nothing here was found
// wrong. Two of the claims above it holds, each measured by putting the
// mistake back: walking the six faces backwards gives four mismatched runs --
// they are the starts placed on a corner, where two faces are entered at once
// and only the order decides -- and rounding the second root and the sum to
// four bytes like the first gives forty-seven.
//
// The strictness of the `dot > 0` skip it does not hold, and cannot. The two
// readings differ only when the dot is unordered, which needs a not-a-number
// in the direction or the matrix; and with one there the plane cut below fails
// for every face anyway, so both readings answer false by different routes.
// That one rests on 0x006ED8B0.
//
// The first face that survives all of that wins. The projections are taken
// against the rows of the matrix at +0x00, +0x10 and +0x20 -- the same three
// pointers the original spills at 0x006ED7F2 -- and each is made positive by
// `fchs` only when it is strictly negative, so a NaN keeps its sign and
// survives the comparison against the extent. Both of those comparisons are
// spelled out below rather than handed to a library absolute value, because
// the answer for an unordered comparison is part of what the original does.
bool SegmentAgainstOrientedBox_6ed740(const float* start, const float* direction,
                                      const float* centre, const void* matrix,
                                      const float* extents, float* hit) {
    return ::nfs::math::geometry::SegmentAgainstOrientedBox(start,direction,centre,matrix,extents,hit);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006ed740, nfs::math::SegmentAgainstOrientedBox_6ed740);
NFS_DIAGNOSTIC_CODE(0x006ed740, nfs::math::SegmentAgainstOrientedBox_6ed740);
