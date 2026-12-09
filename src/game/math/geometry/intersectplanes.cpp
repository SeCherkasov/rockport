#include "game/math/geometry/geometry_kernels.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"

// 0x006C88D0 -- the point where three planes meet.
//
// A plane is four floats: the normal in the first three and the plane constant
// in the fourth. The answer is the classic
//
//     point = -( d1*(n2 x n3) + d2*(n3 x n1) + d3*(n1 x n2) ) / n1.(n2 x n3)
//
// and the original computes it in exactly that shape. Which plane is which is
// fixed by the registers: the first normal arrives in edx, the second in ecx,
// the third in eax, and the answer goes to the three floats edi points at.
// eax also carries the answer out -- one when a point was written, zero when
// the three planes have no single meeting point.
//
// The one caller, 0x006C9382 inside 0x006C8CD0, sets eax, ecx and edx in the
// three instructions before the call and edi far above it; it picks three of
// six planes of a frustum by the low three bits of bl, so this is corner
// extraction. Four register arguments is not a convention C++ can spell, so
// the head is a thunk that lays them down as four ordinary ones -- see
// core/preserve.h for the family it follows.
//
// Everything interesting here is width, and the widths are not uniform.
//
// The nine cross-product components are each rounded on the way to the frame
// (`fstp DWORD PTR [esp+0x20]` on 0x006C8906 and eight more like it), as are
// the nine products with the plane constants (0x006C8A25, 0x006C8A37, ...).
// The determinant is rounded once, at 0x006C89EE, before it is both tested and
// divided into.
//
// The three sums are not alike, and this is the part no reading of the shape
// would give:
//
//   * x is summed wide and rounded once, at `fstp DWORD PTR [esp+0x14]` on
//     0x006C8AEF, then negated as a float and multiplied;
//   * y is summed wide, negated wide, and only then rounded, at `fstp
//     DWORD PTR [esp+0x24]` on 0x006C8B0D. Under directed rounding this
//     differs from rounding the positive sum before its negation;
//   * z is rounded halfway, at `fstp DWORD PTR [esp+0x34]` on 0x006C8AE5,
//     before the third term is added, and from there stays wide through the
//     negation and the multiply. Its outer sum is never rounded.
//
// The reciprocal itself is never stored: `fld DWORD PTR ds:0x89096C` loads the
// image's 1.0f and `fdiv DWORD PTR [esp+0x4]` leaves the quotient on the
// register stack for all three multiplies. 1.0 is the same number in every
// width, so the literal here is the same load.
//
// The rejection test is on the bit pattern of the rounded determinant, not on
// its value: `and esi,0x7F800000` keeps the exponent field alone, and both a
// clear field (zero or denormal) and a full one (infinity or not-a-number)
// answer zero. Written as a comparison it would let a denormal through and
// divide by it.

namespace nfs::math {
namespace {

inline long double Wide(float value) { return value; }

// One rounding to float, forced through memory. Naming the type is not enough
// at -O3: a value the compiler is free to keep on the register stack stays
// eighty bits wide, and the original's `fstp DWORD PTR` does not.
inline float Narrow(long double wide) {
    volatile float slot = static_cast<float>(wide);
    return slot;
}

int IntersectThreePlanesBody(const float* third, const float* first,
                             const float* second, float* out) {
    return ::nfs::math::geometry::IntersectThreePlanes(third,first,second,out);
}

}  // namespace

// The marker is not one core/preserve.h defines: no macro there carries this
// set of registers, and a set with one consumer does not belong in the shared
// header. It is spelled the way that family spells them -- the registers in
// the order the body takes them, then the convention the rest would stand on
// -- so that `make livein` reads the same thing off this head.
#ifndef NFS_TAKES_EAX_EDX_ECX_EDI_CDECL
#define NFS_TAKES_EAX_EDX_ECX_EDI_CDECL
#endif

NFS_TAKES_EAX_EDX_ECX_EDI_CDECL __attribute__((naked)) int
IntersectThreePlanes_6c88d0([[maybe_unused]] const float* third,
                            [[maybe_unused]] const float* first,
                            [[maybe_unused]] const float* second,
                            [[maybe_unused]] float* out) {
    // eax goes down before it is taken as scratch for the call.
    __asm__ volatile("push %%edi\n\t"
                     "push %%ecx\n\t"
                     "push %%edx\n\t"
                     "push %%eax\n\t"
                     "mov %0, %%eax\n\t"
                     "call *%%eax\n\t"
                     "lea 0x10(%%esp), %%esp\n\t"
                     "ret" ::"i"(&IntersectThreePlanesBody));
    __builtin_unreachable();
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006c88d0, nfs::math::IntersectThreePlanes_6c88d0);
NFS_DIAGNOSTIC_CODE(0x006c88d0, nfs::math::IntersectThreePlanes_6c88d0);
