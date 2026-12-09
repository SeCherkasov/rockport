#include "game/math/geometry/legacy_geometry.h"
#include "core/hook.h"
#include "core/original.h"

// The thirty-third slice of the band.
//
// The other way round from the thirty-second: here the first matrix is carried
// through the second, and the answer comes last rather than first.
//
// The sixteen cells are written where they land as they are worked out, not
// gathered and copied, so the answer is checked against both sources up front:
// if it is either of them the cells go into a block on the stack and are copied
// across at the end, and if it is neither they go straight into it. The check
// is by pointer, not by overlap, so an answer that merely overlaps one of the
// two is written through the fast way, as the original does.
//
// Each cell is a sum of four products worked out entirely on the x87 stack and
// rounded once at the store. The four are gathered in a different order in
// nearly every cell, and the two halves of each product are loaded in a
// different order again, so all sixteen are written out as the original has
// them.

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

// The first matrix carried through the second, four rows of four floats each.
// The answer may be either of the two it is made from.


}  // namespace nfs::math

NFS_BIND_CODE(0x005c6ec0, nfs::math::MultiplyMatricesForward);
NFS_DIAGNOSTIC_CODE(0x005c6ec0, nfs::math::MultiplyMatricesForward);
