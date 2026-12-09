#include "game/math/geometry/geometry_kernels.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// 0x004875B0 -- where the segment from `start` to `end` crosses the plane that
// passes through `origin` with normal `normal`, written into `out`; false when
// the segment runs along the plane or crosses it outside its own ends.
//
// Its one caller, 0x004879B0, reaches it at 0x00488085 and reads the answer as
// `test al,al`, so the result is a bool and the stack is cleaned by the caller
// (`add esp,0x4` at 0x0048808A). Four of the five arguments arrive in
// registers -- eax the plane point, esi the segment end, edi the normal, edx
// the output -- and only the segment start is on the stack. No calling
// convention says that, hence the thunk at the bottom.
//
// Three things in this body are deliberate and would be wrong if written the
// obvious way.
//
// The denominator lives in two widths at once. `fst DWORD PTR [esp+0x8]` at
// 0x004875E8 rounds it into the argument slot without taking it off the
// register stack, so the sign test at 0x004875EC asks the wide value while the
// division at 0x00487626 divides by the rounded one. The parameter does the
// same at 0x0048762A: the guard against zero at 0x0048762E reads the wide
// value, the guard against one at 0x0048763F reads the rounded one, and every
// coordinate below is multiplied by the rounded one.
//
// The first component of the direction is copied out as a word. `fst
// DWORD PTR [esp]` at 0x004875C9 leaves the rounded value in the slot, and
// 0x0048764C picks it up with `mov eax,DWORD PTR [esp]` -- an integer move,
// not a load onto the register stack. The other two components are recomputed
// at 0x00487651 and 0x0048765C and do go through the coprocessor. A signalling
// NaN survives one road and not the other, so the two cannot be written alike.
//
// Every branch is the negation the original tests, so an unordered compare
// lands on the same side here as there:
//
//   0x004875F8  test ah,0x5  + jp   -- !(wide denominator < 0); no negation
//   0x0048760A  test ah,0x41 + jp   -- !(|denominator| <= 1e-6); divide
//   0x00487636  test ah,0x1  + jne  -- less or unordered; refuse
//   0x0048764A  test ah,0x41 + jp   -- !(rounded <= 1); refuse

namespace nfs::math {
namespace {

// The width the original keeps on the register stack: one wide operand is what
// makes the operation wide, and a `long double` name over two floats does not.
inline long double Wide(float value) { return value; }

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// Rounding the original forces with `fstp` into memory it reads back. A named
// `float` is not enough at -O3: GCC keeps the wide value alongside the store.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// The bits in a slot, read the way 0x0048764C reads them -- as a word, without
// a trip through the coprocessor.
inline unsigned BitsOf(volatile float& slot) {
    unsigned bits = 0;
    __builtin_memcpy(&bits, const_cast<const float*>(&slot), sizeof bits);
    return bits;
}

bool CrossSegmentWithPlaneBody(const float* point, const float* end,
                               const float* normal, float* out,
                               const float* start) {
    return ::nfs::math::geometry::CrossSegmentWithPlane(point,end,normal,out,start);
}

}  // namespace

NFS_TAKE_EAX_ESI_EDI_EDX_CDECL_R(1, bool, CrossSegmentWithPlane_4875b0,
                                 (const float*), CrossSegmentWithPlaneBody)

}  // namespace nfs::math

NFS_BIND_CODE(0x004875b0, nfs::math::CrossSegmentWithPlane_4875b0);
NFS_DIAGNOSTIC_CODE(0x004875b0, nfs::math::CrossSegmentWithPlane_4875b0);
