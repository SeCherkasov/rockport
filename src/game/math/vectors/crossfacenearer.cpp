#include "core/hook.h"
#include "core/original.h"
#include "game/math/calculation.h"
#include <cmath>

// 0x00726E30 -- the nearest crossing of a segment with this face, kept only
// when it beats what the caller already has.
//
// Thiscall, seven stack arguments, `ret 0x1C`. Nobody in the image calls it:
// it is reached through a table, and the seven arguments were read off the
// frame rather than off any call site. In order: the running best distance
// (read and written through the pointer), the two ends of the segment, the two
// corners of the box the caller is searching, a byte that turns the facing test
// off, and an optional place to leave the crossing point.
//
// The object is a face: a count in the signed byte at +0x09, that many points
// of four words each from +0x30, and the plane normal at +0x70. The three
// helpers it leans on are all ours -- 0x0045FBA0 (`math::Copy3Twice`),
// 0x0045FBD0 (`math::GrowBoxCorners`) and 0x0045FED0 (`math::BoxesOverlap`) --
// and so is the crossing itself, 0x00726D20 (`SegmentCrossesFace_726d20` in
// math/segmentcrossesface.cpp).
//
// Three cheap answers stand before the expensive one, in this order: the box
// around the face must meet the caller's box, the segment must actually cross
// the plane inside the face, and the crossing must be nearer than the running
// best. The box is built here every call, from the points, and the loop starts
// at the second point because the first seeded both corners.
//
// The facing test is skipped when the byte says so. When it is not, the
// direction from the near end of the segment to the crossing must point against
// the plane normal -- `test ah,0x5; jp` on 0x00726EF9 carries greater, equal
// and unordered away together, so it is the plain `dot < 0.0f`. The distance
// test above it is written the same way (`jp` on 0x00726F1D): the running best
// wins ties and not-a-number alike.
//
// Widths. The three differences, their dot with the normal, the three squares
// and the root are all on the register stack from first to last -- there is not
// one `fstp DWORD PTR` between 0x00726EC0 and the compare on 0x00726F16 -- so
// the length is compared against the caller's word at eighty bits and only then
// rounded into it, at `fstp DWORD PTR [ecx]` on 0x00726F22. Writing the length
// to a `float` first would decide the comparison on the rounded value.
//
// The crossing point is handed on as three raw words, which is what the
// original does with it (`mov` on 0x00726F30, 0x00726F36 and 0x00726F39).
//
// The order of the three squares is the original's: the middle component
// first, then the first, then the last. It is not the order a reader would
// choose, and on unequal magnitudes it is not the same sum.

namespace nfs::math {
// Still in the debt directory: math/segmentcrossesface.cpp holds the body.
unsigned char NFS_THISCALL SegmentCrossesFace_726d20(void* self,
                                                     const void* from,
                                                     const void* to,
                                                     void* hit);
}  // namespace nfs::math

namespace nfs::math {

// 0x0045FBA0, 0x0045FBD0, 0x0045FED0 -- all ours, all cdecl.
float* Copy3Twice(float* first, float* second, const float* source);
void GrowBoxCorners(float* low, float* high, const float* point);
int BoxesOverlap(const float* low, const float* high, const float* otherLow,
                 const float* otherHigh);

}  // namespace nfs::math

namespace nfs::math {

// 0x00726D20, ours -- math/segmentcrossesface.cpp. Thiscall, three stack
// arguments.


namespace {

template <class T>
inline T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}


}  // namespace

unsigned char NFS_THISCALL CrossFaceIfNearer_726e30(void* self, float* best,
                                                    const float* from,
                                                    const float* to,
                                                    const float* searchLow,
                                                    const float* searchHigh,
                                                    unsigned char bothSides,
                                                    float* crossing) {
    return WithPrecision([&]<class Real>() -> unsigned char {
    float low[3];
    float high[3];
    ::nfs::math::Copy3Twice(low, high, &At<float>(self, 0x30u));

    const signed char count = At<signed char>(self, 0x09u);
    for (int index = 1; index < count; ++index) {
        ::nfs::math::GrowBoxCorners(low, high,
                                    &At<float>(self, 0x30u + index * 0x10u));
    }

    if (::nfs::math::BoxesOverlap(low, high, searchLow, searchHigh) == 0) {
        return 0u;
    }

    float hit[3];
    if (::nfs::math::SegmentCrossesFace_726d20(self, from, to, hit) == 0u) {
        return 0u;
    }

    const Real dx = Real(hit[0]) - from[0];
    const Real dy = Real(hit[1]) - from[1];
    const Real dz = Real(hit[2]) - from[2];

    if (bothSides == 0u) {
        const Real facing =
            (dy * At<float>(self, 0x74u) + dz * At<float>(self, 0x78u)) +
            dx * At<float>(self, 0x70u);
        if (!(facing < 0.0L)) {
            return 0u;
        }
    }

    const Real length = std::sqrt((dy * dy + dx * dx) + dz * dz);
    if (!(length < *best)) {
        return 0u;
    }

    *best = static_cast<float>(length);
    if (crossing != nullptr) {
        // Three word copies in the original (`mov` on 0x00726F30 and the two
        // below it), not three stores through the coprocessor: a signalling
        // not-a-number crosses this unchanged, and `crossing[0] = hit[0]`
        // would quiet it.
        __builtin_memcpy(crossing, hit, 3 * sizeof(float));
    }
    return 1u;
    });
}

}  // namespace nfs::math

NFS_BIND_CODE(0x00726e30, nfs::math::CrossFaceIfNearer_726e30);
NFS_DIAGNOSTIC_CODE(0x00726e30, nfs::math::CrossFaceIfNearer_726e30);
