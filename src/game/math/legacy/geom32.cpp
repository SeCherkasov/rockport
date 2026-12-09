#include "game/math/geometry/legacy_geometry.h"
#include "core/hook.h"
#include "core/original.h"

// The thirty-second slice of the band.
//
// Two four-by-fours multiplied together. Every one of the sixteen cells is a
// sum of four products worked out entirely on the x87 stack, so nothing rounds
// until the cell is stored, and no two cells gather their four products in the
// same order. Those orders are not the same number to the last bit, so all
// sixteen are written out as the original has them rather than rolled into
// loops.
//
// The sixteen cells are laid out in a block of their own and only copied to the
// answer at the end, which is how the original does it and what lets the answer
// be either of the two it is made from.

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

inline long double Wide(float value) { return value; }

// One term of a sum of four, kept at stack width the way the original keeps it.
inline long double Product(float left, float right) { return left * Wide(right); }

}  // namespace

// The second matrix carried through the first, four rows of four floats each.


}  // namespace nfs::math

NFS_BIND_CODE(0x005b6a30, nfs::math::MultiplyMatrices);
NFS_DIAGNOSTIC_CODE(0x005b6a30, nfs::math::MultiplyMatrices);
