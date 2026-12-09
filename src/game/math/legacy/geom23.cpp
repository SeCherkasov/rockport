#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The twenty-third slice of the band.
//
// The two row scans are twins that differ in one branch: one keeps the smallest
// entry above nought and the other the largest. Both start from the row's first
// entry whether or not that entry is above nought, so a row beginning with a
// nought hands that nought back when nothing beats it. MSVC unrolled the walk
// fourfold; there is no early exit in it, so the unrolling changes nothing that
// can be seen and the plain loop is what is written here.
//
// The turn about an axis is the usual build, with the angle taken in degrees
// and an axis that is brought to unit length on the way. An angle of exactly
// nought — after the scaling — takes the short path and lays down the three
// diagonal ones without touching the fourth column.
//
// The row unpacking reads signed words, shifts them as whole words and lets the
// shift run off the top where it will: the third component of each row is a
// word shifted eight and added to another word, then shifted eight again, which
// overflows for a wide enough pair. That is what the original does, so the
// shifts here are done unsigned and read back as signed.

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

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. Neither the name of the
// variable nor a cast narrows anything at -O3 when the whole expression is
// already made of floats; the volatile slot does.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// fild, so the whole word reaches the stack without rounding first.
inline long double FromInt(int value) { return value; }

// The original shifts in a whole register and lets the top bits go.
inline int ShiftLeft(int value, int by) {
    return static_cast<int>(static_cast<unsigned>(value) << by);
}

}  // namespace

// The smallest entry above nought in one row of the table at a hundred and
// forty-four, rows four hundred and four bytes apart and as long as the count
// held at seventeen thousand six hundred and thirty-two. The first entry is
// what the walk starts from.


// The same walk keeping the largest entry above nought instead.


// A turn of a given angle about a given axis, written into the object as three
// rows of four with the fourth slot of each row left alone. The angle arrives
// in degrees; an axis of any length is brought to one on the way.


// Four rows of three floats unpacked from a record of signed words: two words
// per row shifted thirteen, and a third that folds a word shared by all four
// rows together with one word of its own. Everything is scaled by a
// sixty-five-thousand-five-hundred-and-thirty-sixth on the way out.


}  // namespace nfs::math

NFS_BIND_CODE(0x005dc3e0, nfs::math::SmallestPositiveInRow);
NFS_DIAGNOSTIC_CODE(0x005dc3e0, nfs::math::SmallestPositiveInRow);
NFS_BIND_CODE(0x005dc530, nfs::math::LargestPositiveInRow);
NFS_DIAGNOSTIC_CODE(0x005dc530, nfs::math::LargestPositiveInRow);
NFS_BIND_CODE(0x00493700, nfs::math::AxisAngleToRows);
NFS_DIAGNOSTIC_CODE(0x00493700, nfs::math::AxisAngleToRows);
NFS_BIND_CODE(0x00721b70, nfs::math::ExpandPackedFrameRows);
NFS_DIAGNOSTIC_CODE(0x00721b70, nfs::math::ExpandPackedFrameRows);
