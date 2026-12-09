#include "game/math/geometry/legacy_geometry.h"
#include "core/hook.h"
#include "core/original.h"

// The twenty-sixth slice of the band, and the first of the long ones.
//
// A run of four-component records carried through the object's four-by-four.
// Both the reading and the writing walk by a stride the caller gives, and a
// stride of nought is taken to mean four floats. A count of nought returns at
// once; any other count is counted down, so a negative one runs away exactly as
// it does in the original.
//
// There are two loops, and which one runs is decided by whether the reading and
// the writing start at the same address. When they do, all four answers are
// worked out before any of them is written, so a record is never read back
// after it has been overwritten. When they do not, each answer is written as
// soon as it is worked out. Two loops rather than one is the original's choice
// and it is what is kept here, because the two gather their sums in different
// orders and at full stack width, so the answers are not always the same to the
// last bit.
//
// Nothing here rounds in the middle: every sum of four products stays on the
// x87 stack and meets a float only when it is stored.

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
inline long double Product(float left, float right) {
    return left * Wide(right);
}

// The same term, read from memory at the point of use rather than from a name.
// The second loop needs it that way: see the note above the loop.
inline long double Term(const void* left, unsigned leftOffset,
                        const void* right, unsigned rightOffset) {
    return At<float>(left, leftOffset) * Wide(At<float>(right, rightOffset));
}

}  // namespace

// A run of records, each four floats, carried through the object's four rows of
// four. The record is treated as the left-hand side, so a component of the
// answer gathers one cell from each row: the first row's cell times the first
// component, and so on down. The strides are byte counts and either may be left
// at nought to mean sixteen.


}  // namespace nfs::math

NFS_BIND_CODE(0x00493010, nfs::math::TransformVectorArray);
NFS_DIAGNOSTIC_CODE(0x00493010, nfs::math::TransformVectorArray);
