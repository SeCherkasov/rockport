#include "game/math/geometry/geometry_kernels.h"
#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/original_data/shared/early_shared_numeric_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/math/legacy/rawmath.h"
#include "game/math/vectors/vector_constants.h"
#include "core/original_data/shared/objects.h"

namespace nfs::math {


long double NFS_REGPARM3 DistanceToSphereExit_487500(const float* centre, const float* point, const float* direction, float radius);;
using DistanceToSphereExit_487500Fn = long double NFS_REGPARM3(const float* centre, const float* point, const float* direction, float radius);;
}  // namespace nfs::math

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
void PublishUnitVector_40feb0(const float* source, float* destination);
}  // namespace nfs::math



// Sphere against a moving oriented box, zDynamics.obj neighbourhood (reached
// only through the argument-swapping forwarder 0x0048C0E0 in
// car/axisofheld.cpp). Belongs next to math/dynamicscollisiongeometry.cpp.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(base) + offset);
}

inline float Constant(unsigned address) {
    return *reinterpret_cast<const float*>(address);
}

// One wide operand per operation keeps the arithmetic on the coprocessor at
// its full width, as the original leaves it between its stores.
inline long double Wide(float value) { return value; }

// Every `fst`/`fstp DWORD` of the original: the value rounded to float.
inline float Narrow(long double value) {
    volatile float slot = static_cast<float>(value);
    return slot;
}

// 0x005C5E80: `fld [esp+4]; fsqrt; ret`, answer at full width.
using SqrtFn = long double(float value);

// 0x0040FEB0, cdecl, bare `ret`: destination = source / |source| over three
// components (zero when the length compares equal to zero).
using UnitFn = void(const float* source, float* destination);

// 0x00487500 (ours: DistanceToSphereExit_487500): centre in eax, point in edx,
// direction in ecx, radius on the stack; the caller compares st(0) before it
// stores it, so the answer is taken at full width.
using ExitFn = float NFS_REGPARM3(const float* centre,
                                        const float* point,
                                        const float* direction,
                                        float radius);

}  // namespace

// 0x0048B5D0, 2428 bytes, cdecl, bare `ret`. Sphere (arg 1: centre +0x00,
// radius +0x90, velocity +0xA0) against an oriented box (arg 2: centre +0x00,
// axes as rows at +0x10/+0x20/+0x30, half extents +0x90..+0x98, velocity
// +0xA0). Fills the contact (arg 3): point +0x70, normal +0x80, depth +0xAC
// (negative for a hit), word +0x9E; answers 1 on contact, else 0.
//
// Entry (0x0048B5D0..0x0048B709): relative velocity v = sphere - box (+0xA0),
// relative centre d, previous relative centre w = d - v; +0x70 and +0x80 are
// set to the four words at 0x008A2FD0; face[k] = 4 * the product of the other
// two half extents, and `volume` = face[2] * face[1] * face[0].
//
// Per axis (0x0048B710..0x0048B7D4): sign = w.axis > 0 ? 1 : -1; the signed
// projections of d and w; a gap wider than extent + radius answers 0 at once;
// `inside` counts the axes where d stays within the extent; A[i] (now) and
// B[i] (before) are how deep the sphere reaches past the face.
//
// Fewer than three axes inside (0x0048B7DA..0x0048B932): the push-out `acc`
// sums (A - radius) * sign * axis over the axes crossed from outside; with
// none crossed, the face path below. The contact point is centre + acc.
//
// Swept test (0x0048B938..0x0048BBE4): along the last step D from Q (the
// previous centre), the nearest approach of the contact point, then either
// a rounded-edge normal (volume > 0) or the face of a crossed axis.
//
// Otherwise (0x0048BBE9..0x0048BDFD): with volume > 0 the normalised push-out
// against the relative velocity, else the exit of the sphere along the face
// normal (0x00487500).
//
// All three axes inside (0x0048BE2B..0x0048BEF0): the face with the smallest
// B among those whose face[] is positive; the point is pushed out along it.
//
// Every compare is written with the original's mask and jump; see the notes
// at each.
bool CollideSphereBox_48b5d0(void* sphere, const void* box, void* contact) {
    return ::nfs::math::geometry::CollideSphereBox(sphere,box,contact);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0048b5d0, nfs::math::CollideSphereBox_48b5d0);
NFS_DIAGNOSTIC_CODE(0x0048b5d0, nfs::math::CollideSphereBox_48b5d0);
