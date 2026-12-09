#include "game/math/geometry/legacy_geometry.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// The thirty-fifth slice of the band.
//
// Two turned boxes tested against one another by the six axes their own frames
// give. A box is a four-by-four whose first row is where it stands and whose
// other three are its directions, a second four-by-four at sixty-four whose
// three rows are those directions carried out to the faces, and three reaches
// at one hundred and sixty. Each axis is tried in turn: the gap between the two
// standing places is thrown onto it, the axis's own reach is taken off, and
// then the three rows of the other box's second matrix are taken off by how far
// each reaches along the axis. What is left over is how deep the two are into
// one another along that axis, and one axis left over above nought is enough to
// say they are apart.
//
// The same walk runs twice with the two boxes changing places, so all six axes
// are tried. Within a walk the three axes are tried out of order — first, third,
// second — which is what the original does with the counter and is kept.
//
// While the axis is being worked out the far box's standing place is walked
// towards the near one, a row at a time, by whichever way each row leans; that
// walk ends at the corner of the far box that faces the near one, and it is
// that corner, along with the shallowest axis so far, that is written into the
// answer at one hundred and twelve and one hundred and forty-four.
//
// The axis is turned to face one way before any of that: if the gap throws onto
// it at nought or above, the axis is turned round and the throw kept, and if it
// throws below, the throw is turned round and the axis kept. A throw that
// answers neither way turns the axis, which is the same path as at or above.
//
// The first of the three rows has its lean stored to a float and read back for
// the test, while the second and third are tested at stack width; the running
// depth is taken off at stack width in all three and rounded once each time.
// That difference is the original's and is kept.
//
// Which way the axis is written into the answer turns on whether the answer is
// the very object whose axis it is. It is written turned round when it is not,
// and as it stands when it is.
//
// Two of those the stand holds outright. Walking the three axes in order
// instead of first, third, second gives twelve mismatched runs; testing the
// first row's lean at stack width instead of through the float gives twelve
// more, and only because the set carries a pair whose lean is exactly
// -2^-161 -- there and nowhere else does the float have no value to hold and
// the wide copy does.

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

inline long double Wide(float value) { return value; }

inline long double Product(float left, float right) { return left * Wide(right); }

// How far a row leans along the axis.
inline long double Lean(const float* axis, const void* row) {
    return (Product(axis[1], At<float>(row, 0x04)) +
            Product(axis[2], At<float>(row, 0x08))) +
           Product(axis[0], At<float>(row, 0x00));
}

}  // namespace

// Whether the two turned boxes are into one another. The shallowest axis and
// the corner that faces along it are left in the answer.


}  // namespace nfs::math

NFS_BIND_CODE(0x006e7d20, nfs::math::TurnedBoxesOverlap);
NFS_DIAGNOSTIC_CODE(0x006e7d20, nfs::math::TurnedBoxesOverlap);
