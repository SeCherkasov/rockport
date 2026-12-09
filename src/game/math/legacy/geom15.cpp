#include "game/math/geometry/legacy_geometry.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/shared_float_operands.h"
#include "core/original_data/shared/split_scalar_operands.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/helipoly.h"
#include "core/original_data/shared/objects.h"

// The fifteenth slice of the band.
//
// The point turn here is the vector turn of geom14 with one more store: a one
// in the fourth component. Everything before that store is the same code at a
// different address, and it is written out again rather than shared, because
// that is how the original carries it.
//
// The affine build is the third quaternion-to-matrix in this set and the only
// one that subtracts its two squares one after the other instead of taking
// their sum away in one step. The rounding differs between the two forms, so
// it is not a rewrite that can be folded into the others.
//
// The table search takes a true absolute value — `fabs`, not a compare and a
// negate — so a NaN key stays a NaN and falls through every test to the end.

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

inline long double Absolute(long double value) {
    long double result;
    __asm__("fabs" : "=t"(result) : "0"(value));
    return result;
}

inline long double Doubled(long double value) { return value + value; }

inline long double Wide(float value) { return value; }

// One `fst`/`fstp` of the original into four bytes. A `const float` name is
// not a narrowing at -O3 when the expression is already made of floats, and a
// cast is not one either; the volatile slot is.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

}  // namespace

// A point turned by a quaternion: the three components come out as they do
// for a vector, and the fourth is set to one. The original writes that one as
// an integer bit pattern, and it writes it before the third component.


// Where a key sits in a table of ascending or descending values, given back
// as a position rather than as a value: the fractional index divided by the
// object's step and offset by its base. A key that lands within a millionth
// of an entry answers that entry's index outright — except at the very first
// entry, where the original answers with the entry itself and not with a
// position at all. That is kept. A key past the end answers the last index.
// Every exit of the original ends on `fadd` or `fld` and then `ret` --
// 0x0065345E, 0x006534E0, 0x006534F5 and 0x00653524 -- so the answer is left
// in st(0) at the full width of the register stack. Declared `float`, the
// replacement asks GCC for an `fstps`/`flds` before the return and hands the
// caller a number the original never produced.
long double NFS_THISCALL LocateInKeyTable(const void* self, float key) {
    const float* table = At<const float*>(self, 0x10);

    if (Absolute(key - table[0]) < Constant(NFS_AT_INT(sharedAudioAndMathFloat1eMinus6))) { return table[0]; }

    int side = table[0] < key ? 1 : 0;
    const int count = At<int>(self, 0x00);
    int index = 1;

    while (count > 1) {
        if (Absolute(key - table[index]) < Constant(NFS_AT_INT(sharedAudioAndMathFloat1eMinus6))) {
            return index / At<float>(self, 0x0c) + At<float>(self, 0x04);
        }

        const int here = table[index] < key ? 1 : 0;
        if (here != side) {
            const long double fraction = (Wide(key) - table[index - 1]) /
                                         (Wide(table[index]) - table[index - 1]);
            return (fraction + (index - 1)) / At<float>(self, 0x0c) +
                   At<float>(self, 0x04);
        }

        side = here;
        ++index;
        if (index >= count) { break; }
    }

    return (count - 1) / At<float>(self, 0x0c) + At<float>(self, 0x04);
}

// A quaternion spread into a four-by-four with sixteen-byte rows, the
// quaternion being the object rather than an argument. The diagonal is built
// by taking the two squares away one at a time; geom14's copy takes their sum
// away in one step, and the two round differently.


// Nine signed sixteen-bit words in three rows of six bytes, transposed into
// the three rows of a matrix with a stride of sixteen. The two leading source
// rows are scaled by a quarter and the trailing one by a sixteenth, so the
// third column of the answer carries a different scale from the other two.


}  // namespace nfs::math

NFS_BIND_CODE(0x00653440, nfs::math::LocateInKeyTable);
NFS_DIAGNOSTIC_CODE(0x00653440, nfs::math::LocateInKeyTable);
NFS_BIND_CODE(0x0073d1b0, nfs::math::TransposePackedShortsScaled);
NFS_DIAGNOSTIC_CODE(0x0073d1b0, nfs::math::TransposePackedShortsScaled);
