#include "game/math/geometry/geometry_kernels.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// NearestEdgeDistance, zTrack.obj.

namespace nfs::math {
namespace {

// fsqrt on what is already on the x87 stack. sqrtf would be a library call --
// the original makes no call there -- and it would also test errno.
inline float Sqrt(float value) {
    float result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

// Naming a value `long double` does not make the expression around it wide:
// GCC spills such a value with `fstps`. Widening the first operand does.
inline long double Wide(float value) { return value; }

// The same instruction with the answer left at the register's full width.
// `fsqrt` does not round to the operand's size, and where the original goes
// straight from it into a comparison the wide value is what gets compared.
inline long double SqrtWide(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// 0x00722660. Answers how far a point is from the outline of a convex shape,
// stopping early once the answer is already better than the limit it was given.
//
// The shape carries its vertex count as a *signed byte* at +0x9 and its
// vertices from +0x30 on, sixteen bytes apart, x at +0 and y at +4. Bit 1 of
// the byte at +0xA says the caller has already established the point is worth
// measuring; when it is clear, 0x00722540 is asked first, and anything that is
// not strictly positive answers 0.0 straight away. That comparison is `fcomp`
// plus `test ah,0x41` plus `jp`, which leaves the unordered case on the
// measuring side, so it is spelled `!(x <= 0)` rather than `x > 0`.
//
// Each edge runs from vertex i to vertex (i+1) mod count -- the original takes
// the modulo with a real `idiv` every turn -- and the distance from the point
// to that segment is taken in the usual three cases:
//
//   t < 0        the foot lies before the near end:  hypot(t, perp)
//   0 <= t <= L  the foot lies on the edge:          |perp|
//   t > L        the foot lies past the far end:     hypot(t - L, perp)
//
// where t and perp are the point's coordinates in the edge's own frame. The
// edge is normalised by 0x0045F3C0, which is handed the *same* address twice --
// it is a normalise-in-place, and it writes the length over its own second
// stack argument slot as scratch on the way. The length is taken before that
// call, out of the un-normalised edge, which is why it is computed here rather
// than read back afterwards.
//
// Every one of the four float branches keeps the side the original's `fnstsw`
// parity puts the unordered case on: `t < 0` and `t > L` are strict and ordered
// (a NaN falls into the middle case), `dist < best` is strict, and the early
// exit `dist < limit` is strict too.
//
// The vertex count is re-read from +0x9 at the bottom of every turn, so a
// shape that shrinks under the loop is followed.
//
// thiscall, two stack arguments, `ret 8`; the answer is a float in st(0).
float NFS_THISCALL NearestEdgeDistance_722660(void* self, const float* point,
                                              float limit) {
    unsigned char* const shape = static_cast<unsigned char*>(self);

    if ((shape[0xa] & 2) == 0) {
        const float inside =
            ::nfs::CodeAt<float NFS_THISCALL(void*, const float*)>(0x00722540u)(self, point);
        if (!(inside > 0.0f)) {
            return 0.0f;
        }
    }

    return geometry::NearestEdgeDistance(point,shape+0x30,
        reinterpret_cast<const signed char*>(shape+9),16u,limit);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00722660, nfs::math::NearestEdgeDistance_722660);
NFS_DIAGNOSTIC_CODE(0x00722660, nfs::math::NearestEdgeDistance_722660);
