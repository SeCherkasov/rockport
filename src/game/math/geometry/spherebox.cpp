#include "game/math/geometry/geometry_kernels.h"
#include "core/field.h"
#include "game/math/vectors/vector_constants.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "core/original_data/shared/objects.h"


// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
void Normalise4_4884a0(const float* source, float* destination);
}  // namespace nfs::attrib



// SphereAgainstOrientedBox, zSim.obj.

// A thirty-fifth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x006EC5C0, sphere against oriented box.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x005C5E80: `fld DWORD PTR [esp+0x4]; fsqrt; ret`. Cdecl, one float,
// answer on the register stack at its full width.
using SqrtFn = long double(float);

// 0x004884A0, bare `ret`, two stack arguments (source, destination). Divides
// a *four*-component vector by its own length and writes all four -- the
// fourth is not a stray, the original seeds it with 1.0 below. When the
// length is zero it writes zeroes.
using Normalize4Fn = void(const float* source, float* out);

}  // namespace

// 0x006EC5C0, bare `ret` and every argument off the stack -- cdecl, three
// arguments, answer in al. Its one caller at 0x006ECAE7 and 0x006ECB19 passes
// three pointers and, on the two sites, swaps which of the first and third are
// the same object.
//
// It asks whether the sphere `sphere` meets the oriented box `box` and, if so,
// fills a contact in `contact`.
//
//   sphere: position at +0x00..+0x08, radius at +0xA0;
//   box:    position at +0x00..+0x08, the three axis rows at +0x10, +0x20 and
//           +0x30, half extents at +0xA0..+0xA8;
//   contact: the meeting point at +0x70 (four floats -- the fourth is seeded
//           1.0 from the constant vector at 0x008A2FD0 and then divided
//           through by the normalise below), the normal at +0x80 (four floats
//           again, written by 0x004884A0), the depth at +0x90.
//
// The separating-axis pass at 0x006EC630 runs the box's three axes. For each
// it projects the centre-to-centre offset, keeps the projection with its sign
// and without, and rejects the pair outright the moment the unsigned
// projection reaches the extent plus the radius. The slack it keeps --
// `|projection| - (extent + radius)`, negative while they overlap -- is the
// penetration along that axis.
//
// Surviving that, the sphere centre is either inside the box's slab on every
// axis or outside on at least one, and the two are answered differently:
//
//   * inside: there is no meaningful direction from the geometry, so the
//     shallowest axis is taken -- the largest penetration, since they are all
//     negative -- and the contact is pushed straight out along it. The normal
//     is that axis row, signed against the projection;
//   * outside: the offset is pushed back inside each violated slab in turn,
//     accumulating into +0x70, and the length of what is left is the real
//     distance. Longer than the radius and the pair does not meet after all;
//     exactly zero and it is refused too, because there would be no direction
//     to normalise.
//
// Two details of the arithmetic are kept as the original has them. The length
// is compared against the radius at the register's full width but is *stored*
// to a float slot at 0x006EC8B3 and read back from there for everything that
// follows, so the depth is computed from the rounded copy while the accept
// test used the unrounded one. And every comparison is written so that an
// unordered answer goes the way `fnstsw` sends it: an axis whose projection is
// NaN is not rejected by the separating-axis test, but it does count as
// "outside" for the branch, and a NaN length is accepted rather than refused.
//
// The normal is negated at the end unless the contact *is* the sphere, which
// is how the caller asks for the other side of the same meeting.
bool SphereAgainstOrientedBox_6ec5c0(void* sphere, void* box, void* contact) {
    return ::nfs::math::geometry::SphereAgainstOrientedBox(sphere,box,contact);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x006ec5c0, nfs::math::SphereAgainstOrientedBox_6ec5c0);
NFS_DIAGNOSTIC_CODE(0x006ec5c0, nfs::math::SphereAgainstOrientedBox_6ec5c0);
