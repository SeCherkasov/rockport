#include "game/math/geometry/geometry_kernels.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::ai {
void Project_6e9400(const float* query, const float* origin, float scale, const float* delta, float* nearest);
}  // namespace nfs::ai
namespace nfs::math {
void GuardedDifferenceAndInverseSquare(const float* from, const float* to, float* inverse, float* difference);
}  // namespace nfs::math



// SegmentWithinRadius, zSim.obj.

// 0x006ED600 -- "is the query point within the radius of a short segment that
// starts at `origin` and runs `kLength` along `direction`".
//
// cdecl, bare `ret` at 0x006ED668, 0x006ED72F and 0x006ED737: the caller takes
// its five words back. Five arguments, read at [E+0x04]..[E+0x14] once the
// frame is unwound (`sub esp,0x24` then `push esi`, `push edi`, so the base B
// of the locals sits at E-0x2c and the incoming words are at B+0x30..B+0x40).
//
// Three answers, and they are the point of the function: 1 when the segment's
// own start is already inside the radius, 2 when the nearest point of the
// segment is, 0 when neither is.
//
// Two details are read off the frame rather than assumed:
//
//   * the squared radius is written back over the incoming argument slot --
//     `fld [esp+0x34] / fmul [esp+0x38] / fstp [esp+0x3c]` are all the same
//     word B+0x3c, which is where the fourth argument arrived. MSVC reuses an
//     incoming slot whose value it has already consumed. The `fstp` is what
//     rounds it, so it is a real float and the volatile slot below is that;
//   * the scalar that 0x006E9390 produces goes into B+0x38, the slot the third
//     argument arrived in -- it had been copied into edi at 0x006ED611 and the
//     slot was free. It is read back at 0x006ED6BF as a word and pushed as a
//     float argument of 0x006E9400, which reads it with `fmul [esp+0xc]`.
//
// The three differences of each distance test stay on the register stack from
// `fsub` to `fcomp` -- nothing spills them -- so they are extended precision
// here, which is why they are `long double` and not `float`.
//
// The two x87 predicates, each read off its own mask:
//
//   test ah,0x5  + jp  (0x006ED648) -- greater, equal and unordered all leave
//                                      through the jump, so the fall-through
//                                      is a strict `<`;
//   test ah,0x41 + jp  (0x006ED70B) -- greater and unordered leave, so the
//                                      fall-through is `<=`.
//
// Both are the plain C++ operator: `<` and `<=` are false on an unordered pair
// and send it the same way the jump does.

namespace nfs::math {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *::nfs::OpaqueAt<T>(address);
}

inline long double Wide(float value) { return value; }

// The original copies the answer word by word (`mov ecx,[esi]` /
// `mov [eax],ecx`), not through the coprocessor: a signalling NaN in the
// source has to arrive as it left.
inline void CopyWord(float* destination, const float* source) {
    __builtin_memcpy(destination, source, sizeof *destination);
}

inline void CopyPoint(float* destination, const float* source) {
    CopyWord(destination + 0, source + 0);
    CopyWord(destination + 1, source + 1);
    CopyWord(destination + 2, source + 2);
}

inline long double SquaredDistance(const float* first,const float* second) {
    return geometry::SquaredDistance(first,second);
}

// 0x0040FE20, cdecl, bare `ret`, two arguments. Length of the source, then
// either the reciprocal of it or zero, then the source scaled by that into the
// destination. It writes its own first argument slot (0x0040FE3D) as scratch,
// which costs the caller nothing.
using NormalizeFn = float* (const float* source, float* destination);

// 0x006E9390, cdecl, bare `ret`, four arguments: delta = second - first, then
// `1 / |delta|^2` into the third, or a zero word when that length is exactly
// zero (`test ah,0x44` + `jp` at 0x006E93DE, so only the equal case falls
// through to the zero).
using DeltaFn = void(const float* first, const float* second, float* inverse,
                     float* delta);

// 0x006E9400, cdecl, bare `ret`, five arguments: the parameter of the query
// point projected on the segment, clamped into [0, 1], then the point at it.
using ProjectFn = void(const float* query, const float* origin, float scale,
                       const float* delta, float* nearest);

}  // namespace

// 0x006ED600, 312 bytes.
int SegmentWithinRadius_6ed600(const float* origin, const float* direction,
                               const float* query, float radius,
                               float* nearest) {
    return geometry::SegmentWithinRadius(origin,direction,query,radius,nearest);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006ed600, nfs::math::SegmentWithinRadius_6ed600);
NFS_DIAGNOSTIC_CODE(0x006ed600, nfs::math::SegmentWithinRadius_6ed600);
