#include "game/math/geometry/geometry_kernels.h"
#include "core/original_data/shared/early_shared_scalar_operands.h"
#include "core/field.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Oriented box against oriented box, Dynamics::Collision::Geometry,
// zDynamics.obj neighbourhood (EA map: zCamera.obj range). Placement: the only
// reference is slot 4 (box, box) of the FindIntersection table 0x00895408
// read by 0x0048C100; its table neighbours are 0x0048B5D0 (sphere, box, in
// math/sphereboxcontact.cpp) and the forwarder 0x0048C0E0, and the Geometry
// constructor 0x0048B5A0 is in math/dynamicscollisiongeometry.cpp. Belongs
// next to math/sphereboxcontact.cpp.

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

// A float moved as a word (`mov r32`), never through the coprocessor.
inline unsigned BitsOf(const float& value) {
    unsigned bits;
    __builtin_memcpy(&bits, &value, sizeof bits);
    return bits;
}

inline const float* Floats(const void* base, unsigned offset) {
    return &At<float>(base, offset);
}

// 0x004875B0 (math/segmentplane.cpp): where the segment from `start` to
// `end` crosses the plane through `point` with normal `normal`, written into
// `out` (three words). eax = point, esi = end, edi = normal, edx = out, the
// start is the one stack word; caller cleans (`add esp,0x4` at 0x0048808A);
// the answer is read as `test al,al` at 0x0048808D.
NFS_PASS_EAX_ESI_EDI_EDX_CDECL_R(
    1, bool, CrossSegmentWithPlane_4879b0Call,
    ([[maybe_unused]] const float* start, [[maybe_unused]] const float* point,
     [[maybe_unused]] const float* end, [[maybe_unused]] const float* normal,
     [[maybe_unused]] float* out),
    0x004875b0u)

}  // namespace

// 0x004879B0, 2196 bytes, cdecl, bare `ret`. Box (arg 1) against box (arg 2):
// centre +0x00, axes as rows +0x10/+0x20/+0x30, the axes scaled by the half
// extents +0x40/+0x50/+0x60, half extents +0x90..+0x98, velocity +0xA0. Fills
// the contact (arg 3): point +0x70 (four words), normal +0x80, which side
// +0x9E, depth +0xAC. Answers 1 (al) on contact.
//
// Phase 1 (0x004879B0..0x00487DD5), two passes with the boxes swapped: for the
// face axes of A in the order 0, 2, 1 the separation along the axis; any
// positive one answers 0 (0x00487CC3). The deepest by `acc - v.n` becomes the
// contact: point = the corner of B furthest into A, normal = the axis (turned
// away from A's side of B unless the contact is A itself, 0x00487CFD).
//
// Phase 2 (0x00487DDB..0x00488243): the corner is checked against the two
// other face axes of the best box; when it lies outside one, the corner is
// mirrored through each face plane of the other box and the segment clipped
// against that face (0x004875B0); a clipped point inside the face answers 1
// with the clipped point and depth (0x0048820F). With both axes inside, 1.
//
// Compares: see the mask at each. The word at +0x7C: the original's success
// path 0x0048820F copies a fourth word from [esp+0x58], a slot the body never
// writes (the callee writes three words): stack garbage. Here the word keeps
// what phase 1 wrote (the fourth word of B's centre, 0x00487D20).
bool CollideBoxBox_4879b0(void* first, void* second, void* contact) {
    return ::nfs::math::geometry::CollideBoxBox(first,second,contact);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x004879b0, nfs::math::CollideBoxBox_4879b0);
NFS_DIAGNOSTIC_CODE(0x004879b0, nfs::math::CollideBoxBox_4879b0);
