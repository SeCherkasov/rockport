#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The twenty-second slice of the band.
//
// The determinant is twenty-four terms of four factors each and never once
// touches memory for a partial: every intermediate lives on the x87 stack, so
// all of it is at full width and none of it rounds until the caller stores the
// answer. Four products are worked out first and held to the end because each
// is used twice. The order the terms are gathered in is the original's, and it
// is not the textbook one, so it is left exactly as it is.
//
// The quaternion build is the usual one with the largest diagonal chosen first:
// when the three diagonal entries add up to more than nought the trace form is
// used, and otherwise the walk starts from whichever diagonal entry is biggest
// and steps round the other two. The index arithmetic is a pair of divisions by
// three in the original, which is what the two remainders here stand for. Note
// that a root of exactly nought leaves the scale as that nought rather than
// dividing, so the three off-diagonal parts come out nought too.
//
// The rotation is the three-cross form: a first cross with the vector, the
// turn's last component blended in, a second cross with the same axis, and the
// inner product carried along beside it.

namespace nfs::math {
namespace {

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

inline long double SquareRoot(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. A `const float` name is
// not a narrowing at -O3 when the expression is already made of floats, and a
// cast is not one either; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// Rows sixteen bytes apart, three of them.
inline float Cell(const void* rows, int row, int column) {
    return At<float>(rows, static_cast<unsigned>(row * 16 + column * 4));
}

inline float Diagonal(const void* rows, int which) {
    return At<float>(rows, static_cast<unsigned>(which * 20));
}

}  // namespace

// The determinant of a four-by-four laid out as four rows of four floats. What
// comes back is left on the stack at full width, which is how the original
// hands it over.


// A turn of four floats read off a three-by-three with sixteen-byte rows. The
// three diagonal entries added together decide which of the two forms is used,
// and the second form picks the largest of them to start from.


// A vector turned by a four-component turn. The first cross and the inner
// product are taken against the turn's first three components, the blend uses
// its fourth, and the second cross runs the same way round as the first. Only
// the leading component of each triple stays on the stack; the other two round
// through a float, so the three are written out one at a time rather than as a
// vector.


}  // namespace nfs::math

NFS_BIND_CODE(0x0045e4d0, nfs::math::fDeterminant);
NFS_DIAGNOSTIC_CODE(0x0045e4d0, nfs::math::fDeterminant);
