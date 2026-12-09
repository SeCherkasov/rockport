#include "game/math/geometry/legacy_geometry.h"
#include "game/math/legacy/native_leaves.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/camera/original_data/objects.h"
#include "game/math/original_data/objects.h"
#include "core/original_data/shared/objects.h"

// The larger vector and matrix work: transforms over arrays, the two-
// dimensional containment tests the traffic and pursuit code runs on the road
// mesh, the packed-colour and packed-normal readers, and a handful of the
// bookkeeping that sits next to them.
//
// Two habits of the original show up repeatedly here and are kept.
//
// It walks arrays by advancing a pointer past the element it is about to read
// and then indexing backwards off it, so a loop body reads [p-0x10], [p-0xc],
// [p-8] rather than [p], [p+4], [p+8]. Written out as an index that is what it
// is, and the transcription below uses the index; the address arithmetic is
// the same either way.
//
// It also leaves values on the x87 stack across a loop as a one-entry cache,
// keyed on the value that would have produced them. One of the loops below
// does exactly that, and the cache is written out rather than elided: the key
// it starts with is deliberately one less than any real key, and on a large
// enough input that difference vanishes and the stale value is used.

namespace nfs::math {
namespace {

// The length below is worked out entirely on the x87 stack and rounded once,
// at the store, so both the squares and the root are kept at stack width. At
// float width a component around 1e30 squares to nothing at all and the length
// comes back as infinity where the original gives the component back.
inline long double Sqrt(long double value) {
    long double result;
    __asm__("fsqrt" : "=t"(result) : "0"(value));
    return result;
}

inline long double Wide(float value) { return value; }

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

}  // namespace

// One vector added into each of an array of four-vectors, scaled so that the
// two agree about what their fourth component means. When the two fourth
// components are already equal the scale is skipped entirely.
//
// The ratio is cached between iterations, keyed on the element's own fourth
// component; the cache starts one below any value it could hold so that the
// first element always computes. On an element whose fourth component is large
// enough that subtracting one changes nothing, the starting cache compares
// equal and a zero ratio is used instead.


// A point inside a convex outline, in the plane the road lies in. The outline
// is given as indices into an array of sixteen-byte vertices, and the point is
// outside as soon as one edge turns the wrong way. The wrap-around edge is
// tested first and the rest in order.


// A point inside a triangle, in the same plane and by the same rule: every one
// of the three edges must turn the same way. An unordered comparison counts as
// outside.


// The point on an infinite line nearest a given one. The line arrives as its
// two ends in one record; nothing clamps the parameter, so the result may lie
// off either end.


// ------------------------------------------------------------- unpacking ----

// Six packed words read out as a normal and a tangent: the first three come
// back signed about zero, the last three as they are.


// One packed byte written into whichever of three slots an index names, with a
// second byte always going to the fourth. The three slots are cleared first,
// so the two that are not chosen come back as zero.


// A packed colour taken apart into four fractions, most significant byte
// first.


// The head of a three-record window into a table of hundred-and-twelve-byte
// entries: the indices of the three, a block of four words copied in beside
// them, and the lengths of the two vectors the second and third records carry.
void NFS_THISCALL OpenRecordWindow(void* self, const void* base,
                                   unsigned index, const void* header) {
    At<unsigned>(self, 0x18) = At<unsigned>(header, 0x00);
    At<unsigned>(self, 0x1c) = At<unsigned>(header, 0x04);
    At<unsigned>(self, 0x20) = At<unsigned>(header, 0x08);
    At<unsigned>(self, 0x24) = At<unsigned>(header, 0x0c);
    At<unsigned>(self, 0x08) = index + 1;
    At<unsigned>(self, 0x04) = index;
    At<const void*>(self, 0x00) = base;
    At<unsigned>(self, 0x0c) = index + 2;

    const char* record =
        static_cast<const char*>(base) + (index + 1) * 0x70 + 0x10;
    long double x = Wide(At<float>(record, 0x20));
    long double y = Wide(At<float>(record, 0x24));
    long double z = Wide(At<float>(record, 0x28));
    At<float>(self, 0x10) = Sqrt((z * z + y * y) + x * x);

    record = static_cast<const char*>(base) + (index + 2) * 0x70 + 0x10;
    x = Wide(At<float>(record, 0x20));
    y = Wide(At<float>(record, 0x24));
    z = Wide(At<float>(record, 0x28));
    At<float>(self, 0x14) = Sqrt((z * z + y * y) + x * x);
}

// 0x00401710. The identity of a 4x4 matrix, written by MSVC as one register
// holding 1.0f and one holding zero: the diagonal at +0x00, +0x14, +0x28 and
// +0x3c takes the first, the twelve other cells the second. The base comes in
// as the only stack argument, so the call is cdecl and the answer is nothing.
//
// The body ends at 0x0040174A; the analysis ran it together with the copy
// below, and both are sized by hand in data/symbols.txt.


// 0x00401750. Sixteen words from the first argument to the second: `mov
// ecx,0x10; rep movsd`, that is the whole 4x4 matrix. Written with the word
// primitive so the module emits the same two bytes rather than a call into
// msvcrt -- see src/core/fill.h and `make calls`.
}  // namespace nfs::math

NFS_BIND_CODE(0x00401710, nfs::math::MakeIdentity4x4);
NFS_DIAGNOSTIC_CODE(0x00401710, nfs::math::MakeIdentity4x4);
NFS_BIND_CODE(0x004019e0, nfs::math::MakeIdentity4x4);
NFS_DIAGNOSTIC_CODE(0x004019e0, nfs::math::MakeIdentity4x4);
NFS_BIND_CODE(0x00401750, nfs::math::CopyMatrix4x4);
NFS_DIAGNOSTIC_CODE(0x00401750, nfs::math::CopyMatrix4x4);
NFS_BIND_CODE(0x004018d0, nfs::math::CopyMatrix4x4);
NFS_DIAGNOSTIC_CODE(0x004018d0, nfs::math::CopyMatrix4x4);
NFS_BIND_CODE(0x00472340, nfs::math::PrepareThreeStepBlocks);
NFS_DIAGNOSTIC_CODE(0x00472340, nfs::math::PrepareThreeStepBlocks);
NFS_BIND_CODE(0x005c72d0, nfs::math::AddScaledToEach);
NFS_DIAGNOSTIC_CODE(0x005c72d0, nfs::math::AddScaledToEach);
NFS_BIND_CODE(0x005cfc00, nfs::math::PointInsideOutline);
NFS_DIAGNOSTIC_CODE(0x005cfc00, nfs::math::PointInsideOutline);
NFS_BIND_CODE(0x005ce080, nfs::math::PointInsideTriangle);
NFS_DIAGNOSTIC_CODE(0x005ce080, nfs::math::PointInsideTriangle);
NFS_BIND_CODE(0x00767990, nfs::math::ClosestPointOnLine);
NFS_DIAGNOSTIC_CODE(0x00767990, nfs::math::ClosestPointOnLine);
NFS_BIND_CODE(0x00494820, nfs::math::UnpackNormalAndTangent);
NFS_DIAGNOSTIC_CODE(0x00494820, nfs::math::UnpackNormalAndTangent);
NFS_BIND_CODE(0x00494c70, nfs::math::UnpackByteIntoSlot);
NFS_DIAGNOSTIC_CODE(0x00494c70, nfs::math::UnpackByteIntoSlot);
NFS_BIND_CODE(0x004fe540, nfs::math::UnpackColour);
NFS_DIAGNOSTIC_CODE(0x004fe540, nfs::math::UnpackColour);
NFS_BIND_CODE(0x004a7e60, nfs::math::OpenRecordWindow);
NFS_DIAGNOSTIC_CODE(0x004a7e60, nfs::math::OpenRecordWindow);
