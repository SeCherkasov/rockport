#if defined(__x86_64__)
#include "game/math/geometry/legacy_geometry.h"
#include "game/math/vectors/vector_middle.h"
namespace nfs::math { void ClosestPointOnSegmentXZ(const float*,const void*,float*); }
namespace nfs::math {
void SubtractFromEach(int count, const float* source, const float* value, float* result);
}  // namespace nfs::math



// 0x00770960 -- answer whether a point lies close to a segment and between its
// ends, measuring only in the x/z plane.
//
// cdecl, plain `ret`, three stack arguments; the answer is a byte, set by
// `mov al,1` on one path and `xor al,al` on the other, so the signature is
// `bool` and only al is promised. Nothing calls it directly in the image, so
// there is no caller to widen that promise.
//
// -- the two helpers -------------------------------------------------------
//
// 0x005C6860 is `ret`, cdecl, four arguments: (count, a, b, out). It runs
// `out[i] = a[i] - b[i]` over three floats, `count` times, with a stride of
// twelve. Every call here passes one, so each is a single vector difference.
// The argument order matters and is easy to get backwards: the disassembly
// reads [esp+0xC] as the minuend and [esp+0x10] as the subtrahend, so the
// second pushed value is subtracted from the first.
//
// 0x007675C0 is `ret`, cdecl, three arguments: (point, segment, out). It drops
// the point onto the segment's line in x/z and writes {x, 0, z} into out. Its
// second argument is a *pair* of four-float vectors -- it reads +0x00/+0x08 for
// one end and +0x10/+0x18 for the other -- which is why the two ends are laid
// out here as one array of eight floats rather than two separate ones. It also
// stores a temporary into its own argument slot on the caller's stack; that is
// legal for cdecl and harmless, but it is the reason the slot cannot be shared.
//
// -- what the body does ----------------------------------------------------
//
//   d0 = a - b                       (the raw arguments, three floats each)
//   if (d0.z*d0.z + d0.x*d0.x < 0.001f)  return true
//
// A degenerate segment answers yes without any further test. Then the three
// points are widened to four floats with a trailing 1.0f -- MSVC built each one
// through a scratch copy first and threw the copy away, and those dead stores
// are not reproduced -- and the point is projected onto the segment.
//
//   d1 = point - projection
//   if (d1.z*d1.z + d1.x*d1.x > 0.00025f)  return false      too far off the line
//   d2 = a - projection
//   d3 = b - projection
//   d4 = a - b                       (from the widened copies this time)
//   if (!(d2.z^2 + d2.x^2 < d4.z^2 + d4.x^2))  return false
//   if (!(d3.z^2 + d3.x^2 < d4.z^2 + d4.x^2))  return false
//   return true
//
// The last two say the projection is nearer to each end than the ends are to
// each other -- that is, it falls between them.
//
// Only x and z are ever squared; the y component of every difference is written
// by the helper and never read. That is the original's, not a simplification.
//
// -- the four comparisons --------------------------------------------------
//
// Each is an x87 compare read through `fnstsw`, and each has its own polarity.
// Working the flag byte out from the mask in the instruction:
//
//   `fcomp m32; test ah,0x5; jnp`   -- greater gives 0x00, less 0x01, equal
//   0x00, unordered 0x05. Odd parity, so the jump, happens only on strictly
//   less. Plain `<` is exact, NaN included.
//
//   `fcomp m32; test ah,0x41; je`   -- greater gives 0x00, less 0x01, equal
//   0x40, unordered 0x41. The jump happens only on strictly greater. Plain `>`
//   is exact, NaN included.
//
//   `fcomp st(1); test ah,0x5; jp`  -- even parity, so the jump, happens on
//   greater, equal *and* unordered. Only strictly less carries on. That one is
//   not `>=`: on a NaN `>=` is false and would carry on where the original
//   bails, so it is written `!(x < y)`.
//
// The sums stay on the x87 stack from four-byte loads with no store in
// between, so they are `Calculation` here and never narrowed.

namespace nfs::math {
namespace {

// 0x005C6860 -- (count, a, b, out), cdecl, `ret`. out = a - b, three floats.
inline void Subtract(int count, const float* a, const float* b, float* out) {
    ::nfs::math::SubtractFromEach(
        count, a, b, out);
}

// 0x007675C0 -- (point, segment, out), cdecl, `ret`. `segment` is two
// four-float vectors laid end to end.
inline void ProjectOnSegment(const float* point, const float* segment,
                             float* out) {
    ::nfs::math::ClosestPointOnSegmentXZ(
        point, segment, out);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// z squared plus x squared, in the order the original loads them, kept in full
// x87 width because the original never stores an intermediate.
inline Calculation FlatSquare(const float* v) {
    return ::nfs::math::WithPrecision([&]<class Real>() -> Calculation {
        return static_cast<Real>(v[2]) * v[2] +
               static_cast<Real>(v[0]) * v[0];
    });
}

}  // namespace

bool PointNearSegment_770960(const float* a, const float* b,
                             const float* point) {
    float span[3];
    Subtract(1, a, b, span);
    if (FlatSquare(span) < 0.001f) {
        return true;
    }

    // The two ends must be contiguous: 0x007675C0 reads the second one at
    // +0x10 of the first.
    float ends[8];
    ends[0] = a[0];
    ends[1] = a[1];
    ends[2] = a[2];
    ends[3] = 1.0f;
    ends[4] = b[0];
    ends[5] = b[1];
    ends[6] = b[2];
    ends[7] = 1.0f;

    float wide_point[4];
    wide_point[0] = point[0];
    wide_point[1] = point[1];
    wide_point[2] = point[2];
    wide_point[3] = 1.0f;

    // 0x007675C0 writes [0], [1] and [2]; [3] is left as it is, exactly as in
    // the original, and nothing reads it.
    float projected[4];
    ProjectOnSegment(wide_point, ends, projected);

    float off_line[3];
    Subtract(1, point, projected, off_line);
    if (FlatSquare(off_line) > 0.00025f) {
        return false;
    }

    float from_a[3];
    Subtract(1, a, projected, from_a);
    float from_b[3];
    Subtract(1, b, projected, from_b);
    float between[3];
    Subtract(1, &ends[0], &ends[4], between);

    const Calculation reach = FlatSquare(between);
    if (!(FlatSquare(from_a) < reach)) {
        return false;
    }
    if (!(FlatSquare(from_b) < reach)) {
        return false;
    }
    return true;
}

}  // namespace nfs::math
#else
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void SubtractFromEach(int count, const float* source, const float* value, float* result);
}  // namespace nfs::math



// 0x00770960 -- answer whether a point lies close to a segment and between its
// ends, measuring only in the x/z plane.
//
// cdecl, plain `ret`, three stack arguments; the answer is a byte, set by
// `mov al,1` on one path and `xor al,al` on the other, so the signature is
// `bool` and only al is promised. Nothing calls it directly in the image, so
// there is no caller to widen that promise.
//
// -- the two helpers -------------------------------------------------------
//
// 0x005C6860 is `ret`, cdecl, four arguments: (count, a, b, out). It runs
// `out[i] = a[i] - b[i]` over three floats, `count` times, with a stride of
// twelve. Every call here passes one, so each is a single vector difference.
// The argument order matters and is easy to get backwards: the disassembly
// reads [esp+0xC] as the minuend and [esp+0x10] as the subtrahend, so the
// second pushed value is subtracted from the first.
//
// 0x007675C0 is `ret`, cdecl, three arguments: (point, segment, out). It drops
// the point onto the segment's line in x/z and writes {x, 0, z} into out. Its
// second argument is a *pair* of four-float vectors -- it reads +0x00/+0x08 for
// one end and +0x10/+0x18 for the other -- which is why the two ends are laid
// out here as one array of eight floats rather than two separate ones. It also
// stores a temporary into its own argument slot on the caller's stack; that is
// legal for cdecl and harmless, but it is the reason the slot cannot be shared.
//
// -- what the body does ----------------------------------------------------
//
//   d0 = a - b                       (the raw arguments, three floats each)
//   if (d0.z*d0.z + d0.x*d0.x < 0.001f)  return true
//
// A degenerate segment answers yes without any further test. Then the three
// points are widened to four floats with a trailing 1.0f -- MSVC built each one
// through a scratch copy first and threw the copy away, and those dead stores
// are not reproduced -- and the point is projected onto the segment.
//
//   d1 = point - projection
//   if (d1.z*d1.z + d1.x*d1.x > 0.00025f)  return false      too far off the line
//   d2 = a - projection
//   d3 = b - projection
//   d4 = a - b                       (from the widened copies this time)
//   if (!(d2.z^2 + d2.x^2 < d4.z^2 + d4.x^2))  return false
//   if (!(d3.z^2 + d3.x^2 < d4.z^2 + d4.x^2))  return false
//   return true
//
// The last two say the projection is nearer to each end than the ends are to
// each other -- that is, it falls between them.
//
// Only x and z are ever squared; the y component of every difference is written
// by the helper and never read. That is the original's, not a simplification.
//
// -- the four comparisons --------------------------------------------------
//
// Each is an x87 compare read through `fnstsw`, and each has its own polarity.
// Working the flag byte out from the mask in the instruction:
//
//   `fcomp m32; test ah,0x5; jnp`   -- greater gives 0x00, less 0x01, equal
//   0x00, unordered 0x05. Odd parity, so the jump, happens only on strictly
//   less. Plain `<` is exact, NaN included.
//
//   `fcomp m32; test ah,0x41; je`   -- greater gives 0x00, less 0x01, equal
//   0x40, unordered 0x41. The jump happens only on strictly greater. Plain `>`
//   is exact, NaN included.
//
//   `fcomp st(1); test ah,0x5; jp`  -- even parity, so the jump, happens on
//   greater, equal *and* unordered. Only strictly less carries on. That one is
//   not `>=`: on a NaN `>=` is false and would carry on where the original
//   bails, so it is written `!(x < y)`.
//
// The sums stay on the x87 stack from four-byte loads with no store in
// between, so they are `long double` here and never narrowed.

namespace nfs::math {
namespace {

// 0x005C6860 -- (count, a, b, out), cdecl, `ret`. out = a - b, three floats.
inline void Subtract(int count, const float* a, const float* b, float* out) {
    ::nfs::Named<void(int, const float*, const float*, float*)>(&::nfs::math::SubtractFromEach)(
        count, a, b, out);
}

// 0x007675C0 -- (point, segment, out), cdecl, `ret`. `segment` is two
// four-float vectors laid end to end.
inline void ProjectOnSegment(const float* point, const float* segment,
                             float* out) {
    ::nfs::CodeAt<void(const float*, const float*, float*)>(0x007675c0u)(
        point, segment, out);
}

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// z squared plus x squared, in the order the original loads them, kept in full
// x87 width because the original never stores an intermediate.
inline long double FlatSquare(const float* v) {
    return static_cast<long double>(v[2]) * v[2] +
           static_cast<long double>(v[0]) * v[0];
}

}  // namespace

bool PointNearSegment_770960(const float* a, const float* b,
                             const float* point) {
    float span[3];
    Subtract(1, a, b, span);
    if (FlatSquare(span) < NFS_OBJ(earlySharedFloat0p001)) {
        return true;
    }

    // The two ends must be contiguous: 0x007675C0 reads the second one at
    // +0x10 of the first.
    float ends[8];
    ends[0] = a[0];
    ends[1] = a[1];
    ends[2] = a[2];
    ends[3] = 1.0f;
    ends[4] = b[0];
    ends[5] = b[1];
    ends[6] = b[2];
    ends[7] = 1.0f;

    float wide_point[4];
    wide_point[0] = point[0];
    wide_point[1] = point[1];
    wide_point[2] = point[2];
    wide_point[3] = 1.0f;

    // 0x007675C0 writes [0], [1] and [2]; [3] is left as it is, exactly as in
    // the original, and nothing reads it.
    float projected[4];
    ProjectOnSegment(wide_point, ends, projected);

    float off_line[3];
    Subtract(1, point, projected, off_line);
    if (FlatSquare(off_line) > NFS_OBJ(sharedQuarterMillisecond)) {
        return false;
    }

    float from_a[3];
    Subtract(1, a, projected, from_a);
    float from_b[3];
    Subtract(1, b, projected, from_b);
    float between[3];
    Subtract(1, &ends[0], &ends[4], between);

    const long double reach = FlatSquare(between);
    if (!(FlatSquare(from_a) < reach)) {
        return false;
    }
    if (!(FlatSquare(from_b) < reach)) {
        return false;
    }
    return true;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00770960, nfs::math::PointNearSegment_770960);
NFS_DIAGNOSTIC_CODE(0x00770960, nfs::math::PointNearSegment_770960);

#endif
