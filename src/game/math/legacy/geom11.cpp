#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "game/math/original_data/historic_approximation_operands.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/original_data/shared/unit_conversion_data.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/matrices/matrix.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The eleventh slice of the band.
//
// The sine below is the game's own, not the library's: a reduction into the
// first turn, a fold into the first quarter, and nine orders of the series.
// The reduction is written as the original writes it — a loop of subtractions
// rather than a remainder — and the second loop does not terminate on a NaN.
// That is the original's behaviour and not an oversight here; the value it
// guards can only be a NaN if the caller handed one in.
//
// The two row turns keep the component they carry through in a register
// across the write that precedes it, which matters when the result and the
// source are the same block. Both are written that way here.

namespace nfs::math {
namespace {

// The width the original keeps on the coprocessor stack. A `long double` name
// over an expression built out of floats does not widen it: by type the
// operation is still narrow, and GCC is free to round it when it spills. One
// wide operand per operation is what makes the arithmetic wide, and this is
// how that operand is spelled.
inline long double Wide(float value) { return value; }

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(self) + offset);
}

template <class T>
inline const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        reinterpret_cast<const char*>(self) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

inline long double Absolute(long double value) {
    long double result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

inline long double Cosine(long double value) {
    long double result;
    __asm__("fcos" : "=t"(result) : "0"(value));
    return result;
}

inline long double Sine(long double value) {
    long double result;
    __asm__("fsin" : "=t"(result) : "0"(value));
    return result;
}

}  // namespace

// The keyed table again, but with the pair laid down the other way round —
// the value first and the key after it. Everything else is the sibling's: the
// ends answer flat, a span narrower than a millionth answers the midpoint, and
// a walk that runs off the end answers the first value.
//
// The answer is `long double` because the original leaves one: the
// interpolating path ends on `fadd` at 0x006538FC and the flat one on `fadd`
// at 0x0065390F, and neither stores the sum on the way out. Declared `float`,
// GCC parks it in a slot and reloads it, and the caller then reads a number
// the original never produced.


// Whether a point stands inside the quadrilateral the four corners make, seen
// from above and taken in order. Four turns, each of which has to come out at
// nought or below. Two of the four sideways reaches are put down as floats and
// two are not, so the four turns are not worked out to the same width — which
// is why they are written out one by one rather than in a loop.


// Eight sixteen-bit fields opened out by the same step. The first four are
// centred on nought and cover minus one to one; the last four are left where
// they land and cover nought to two.


// Four rows turned about the first axis by a fraction of a full circle. The
// first and fourth components of each row are copied as words, so whatever
// they hold survives the turn unaltered.


// The same turn about the third axis: the first two components of each row
// move, the last two are copied as words.


// The game's own sine. The angle is walked down into the first turn and up out
// of the negatives one turn at a time, folded into the first quarter with the
// sign carried alongside, and then run through nine orders of the series. The
// second walk is what the original wrote and it does not end on a NaN.
// The answer is `long double` for the same reason as 0x00653850 above: the
// original ends on `fmul st,st(2)` at 0x006BDB3A and three bare pops, and the
// product is never stored.


// The three moments of a box about its own axes: each one the mass times a
// twelfth of the squares of the other two full sides, and then a per axis
// scale on top. The sides are doubled before they are squared, so what comes
// in are half sides.
// The original returns the destination: the last thing it puts in eax
// is the out pointer, and its callers dereference it right after the
// call. A void replacement drops that -- the same defect that crashed
// 0x0077A740 in a challenge. See `make retval`.


// A box opened out until it holds the sphere. Each of the six sides moves only
// when the sphere reaches past it, and the tests are the original's: a corner
// that has gone to a NaN loses on the low side and wins on the high one.


// Three fields carried forward by the same step and held between nought and
// one. The ceiling is tested against the sum before it is narrowed and the
// floor against it afterwards, which is the original's order: `fst DWORD PTR
// [esp]` at 0x00603EB7 leaves the wide sum on the stack for the ceiling and
// parks a rounded copy for everything below.
void NFS_THISCALL AdvanceThreeClamped(void* self, float step) {
    for (unsigned index = 0; index < 3; ++index) {
        const unsigned offset = index * 4;
        const long double raised = Wide(step) + At<float>(self, offset);
        const float narrowed = raised;

        // `test ah,0x5` with `jp` at 0x00603EC2 sweeps "above", "equal" and
        // the unordered result onto the same branch, so the ceiling is the
        // negation of a strict `<` and not a `>=`: a sum that came out a NaN
        // is written as the ceiling, not written through.
        if (!(raised < Constant(NFS_AT_INT(sharedUnitAndBaseInterface)))) {
            At<float>(self, offset) = Constant(NFS_AT_INT(sharedUnitAndBaseInterface));
        } else if (Constant(NFS_AT_INT(sharedFloatZero)) > narrowed) {
            At<float>(self, offset) = Constant(NFS_AT_INT(sharedFloatZero));
        } else {
            At<float>(self, offset) = narrowed;
        }
    }
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00653850, nfs::math::InterpolateTrailingKeyTable);
NFS_DIAGNOSTIC_CODE(0x00653850, nfs::math::InterpolateTrailingKeyTable);
NFS_BIND_CODE(0x005ce120, nfs::math::PointInsideQuadXZ);
NFS_DIAGNOSTIC_CODE(0x005ce120, nfs::math::PointInsideQuadXZ);
NFS_BIND_CODE(0x00496cc0, nfs::math::UnpackSignedAndUnsignedQuads);
NFS_DIAGNOSTIC_CODE(0x00496cc0, nfs::math::UnpackSignedAndUnsignedQuads);
NFS_BIND_CODE(0x005c6ae0, nfs::math::TurnRowsAboutFirstAxis);
NFS_DIAGNOSTIC_CODE(0x005c6ae0, nfs::math::TurnRowsAboutFirstAxis);
NFS_BIND_CODE(0x005c6c80, nfs::math::TurnRowsAboutThirdAxis);
NFS_DIAGNOSTIC_CODE(0x005c6c80, nfs::math::TurnRowsAboutThirdAxis);
NFS_BIND_CODE(0x006bda80, nfs::math::SineByPolynomial);
NFS_DIAGNOSTIC_CODE(0x006bda80, nfs::math::SineByPolynomial);
NFS_BIND_CODE(0x006e8f50, nfs::math::ComputeBoxInertia);
NFS_DIAGNOSTIC_CODE(0x006e8f50, nfs::math::ComputeBoxInertia);
NFS_BIND_CODE(0x0045fc60, nfs::math::GrowBoxBySphere);
NFS_DIAGNOSTIC_CODE(0x0045fc60, nfs::math::GrowBoxBySphere);
NFS_BIND_CODE(0x00603eb0, nfs::math::AdvanceThreeClamped);
NFS_DIAGNOSTIC_CODE(0x00603eb0, nfs::math::AdvanceThreeClamped);
