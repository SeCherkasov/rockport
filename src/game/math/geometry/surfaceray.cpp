#include "game/math/geometry/geometry_kernels.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {


float Smaller(float left, float right);;
using SmallerFn = float(float left, float right);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.



// 0x00418200 -- where a ray leaves a sphere, given back as a point on the
// sphere's own surface. cdecl, five arguments, plain ret.
//
// The heading is first flattened onto the XZ plane -- the middle component
// is replaced by a literal zero -- and a second vector is built beside it by
// turning that flat heading a quarter turn the same way: (z, 0, -x). Both are
// divided by the flat length, so what the body works with is a pair of unit
// axes lying in the plane, and the offset from the sphere's centre to the
// ray's origin is measured along each of them.
//
// Those two measurements and the flat length give a quadratic in the
// distance along the ray:
//
//     (len^2 - r^2) t^2 + 2 (toward * len) t + (toward^2 + across^2) = 0
//
// and the three coefficients are named `lead`, `mid` and `tail` below. When
// |lead| is above 1e-5 the two roots are taken in the form t = (-mid -+
// sqrt(mid^2 - lead*tail)) / lead and the smaller non-negative one wins:
// both negative and the answer is abandoned, one negative and the other one
// stands, both non-negative and 0x00401DA0 -- a two-argument float minimum
// that hands NaN to its second argument -- picks between them. When |lead|
// is at or below 1e-5 the quadratic has degenerated and the single root
// -tail / (2*mid) is used instead, and only when it is strictly positive.
//
// Every abandoned path falls through to the same place and loads the same
// local, and that local is nought. It was read here as uninitialised at
// first, because nothing between the branches writes it; the write is above
// them all, in the prologue, and it is easy to miss because the slot is
// addressed from three different values of esp. `mov DWORD PTR [esp+0x10],0x0`
// at 0x004182C0 runs at esp = base-0x44 and so clears base-0x34, and the
// failure path's `fld DWORD PTR [esp+0xc]` at 0x00418494 runs at esp =
// base-0x40 and so reads base-0x34: one and the same four bytes. Written as
// an uninitialised slot the abandoned paths answered from whatever the caller
// had left on the stack; see the note in the stand.
//
// The distance, however it was arrived at, places a point along the *raw*
// heading -- not the flattened one -- the offset of that point from the
// centre is normalised, and the radius scales it. A degenerate offset
// answers the zero vector.
//
// Three roundings are asymmetric and all three are kept. The flat heading's
// third unit component is never spilled to a float, so it carries eighty
// bits into the `toward` sum while the other two do not. The hit point's
// third component is likewise never spilled, so its offset against the
// centre is computed eighty bits wide. And `tail` stays on the register
// stack from its two products all the way to the discriminant.

// Проверено стендом (tests/diff/surfaceray_diff.cpp), 601 разбор, расхождений
// нет. Каждое несущее утверждение проверено обратной правкой, и числа ниже —
// то, чего эта правка стоит:
//
//   слот отказа не обнулён (along = 1)          4746
//   hitZ округлён                                142
//   unitZ округлён                                75
//   первый корень сравнён без отрицания            9
//   второй корень взят узким                       0
//   дискриминант сверен округлённым                0
//
// Два последних нуля записаны честно: набор их не слышит, и держатся эти два
// утверждения на дизассемблере — `fst [esp+0x54]` на 0x0041840E оставляет
// широкую копию, а `fcomp` на 0x004183D0 снимает широкое значение, а не
// перечитанный слот. Первый ноль ещё и объясним: узкая и широкая копии
// второго корня расходятся только там, где произведение попадает ровно на
// границу округления, и такой пары в наборе не нашлось.

namespace nfs::math {
namespace {

template <class T>
inline T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005C5E80: square root. The argument arrives as a float on the stack and
// the answer comes back on the register stack at full width.
using SqrtFn = long double(float square);

// 0x00401DA0: the smaller of two floats, and the second one when they do not
// compare. cdecl, plain ret.
using MinFn = float(float first, float second);

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. Naming a local `float` is
// not a narrowing at -O3 when the expression is made of floats, and neither is
// a cast from a wider one -- GCC performs some of those and drops others. The
// volatile slot is the only thing that always narrows.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

void AISteer_Ram(float* answer, const float* centre,
                                 float radius, const float* origin,
                                 const float* heading) {
    ::nfs::math::geometry::SphereSurfaceRay(answer,centre,radius,origin,heading);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00418200, nfs::math::AISteer_Ram);
NFS_DIAGNOSTIC_CODE(0x00418200, nfs::math::AISteer_Ram);
