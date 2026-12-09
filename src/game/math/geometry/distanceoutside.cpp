#include "game/math/geometry/geometry_kernels.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::math {
}  // namespace nfs::math



// VisibleSectionBoundary::GetDistanceOutside (reference name, zTrack.obj):
// how far a point lies outside a closed shape, capped. Belongs next to
// math/distanceoutline.cpp, whose DistanceToOutline_7248a0 is the inside
// measure of the same shape.

namespace nfs::math {
namespace {

template <class T>
inline T Read(const void* base, int offset) {
    T value;
    __builtin_memcpy(&value, static_cast<const unsigned char*>(base) + offset,
                     sizeof value);
    return value;
}

template <class T>
inline T ReadAt(unsigned address) {
    unsigned where = address;
    __asm__("" : "+r"(where));
    T value;
    __builtin_memcpy(&value, reinterpret_cast<const void*>(where),
                     sizeof value);
    return value;
}

// 0x007244F0 (math/geom34.cpp PointInsideRing): the point in eax, the
// number of corners in ecx, the ring as the one stack word, caller cleans;
// answers in al (`test al,al` at 0x0072482B).
NFS_PASS_EAX_ECX_CDECL_R(1, bool, Encloses_7247e0,
                         ([[maybe_unused]] const void* ring,
                          [[maybe_unused]] const float* point,
                          [[maybe_unused]] int corners),
                         0x007244f0u)

}  // namespace

// 0x0045F9F0 bBoundingBoxIsInside: cdecl, the box corners, the point and a
// float margin, passed here as its word.
using Within7247e0Fn = int(const void* low, const void* high,
                           const float* point, unsigned margin);
// 0x00460000 bDistToLine: cdecl, three words; the answer is the full x87
// value the caller compares (`fcom` at 0x00724865).
using Line7247e0Fn = long double(const float* point, const void* from,
                                 const void* to);

// 0x007247E0, 179 bytes. The shape keeps its box at +0xC/+0x14, the corner
// count as a signed byte at +0xA and the corners as float pairs from +0x24.
// A point outside the box widened by `limit` (0x0045F9F0) answers `limit`.
// A point inside the plain box and inside the shape (0x007244F0) answers
// the float at 0x00890968. Otherwise every edge, the far corner taken
// modulo the count re-read each turn, is measured by 0x00460000 and the
// best starts at `limit`: a distance below it (mask 0x5 with `jp`, so an
// unordered one is dropped) is rounded into the slot. Thiscall, two stack
// words, `ret 0x8`, the answer loaded from a float.
float NFS_THISCALL DistanceOutside_7247e0(void* self, const float* point,
                                          float limit) {
    const auto* shape=static_cast<const unsigned char*>(self);
    return geometry::OutlineDistance(reinterpret_cast<const float*>(shape+0x0c),
        reinterpret_cast<const float*>(shape+0x14),reinterpret_cast<const signed char*>(shape+0x0a),
        shape+0x24,point,true,limit);
}

}  // namespace nfs::math

NFS_BIND_CODE(0x007247e0, nfs::math::DistanceOutside_7247e0);
NFS_DIAGNOSTIC_CODE(0x007247e0, nfs::math::DistanceOutside_7247e0);
