#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::car {
void SortThree_6a6b40(void* front, void* middle, void* back);
}  // namespace nfs::car



// MedianOfNine, zPhysicsBehaviors.obj.

namespace nfs::stl {
namespace {
// 0x006A6B40 seen from its callers: three records, cdecl, nothing back.
using SortThreeFn = void(void*, void*, void*);

}  // namespace

// 0x006B16D0. The pivot for a range of records: the ninther.
//
// Below forty-one records it is not worth the trouble and the three given
// pointers are ordered directly. Above it the range is cut into eight and
// three groups of three are ordered -- around the front, around the middle
// and around the back -- and then the three middles of those groups are
// ordered against each other. The middle of the range comes out holding the
// median of nine.
//
// The step is a whole number of records; both `/48` and `/8` truncate toward
// zero, which is what the original's magic multiply and its `cdq; and edx,7`
// do.
void MedianOfNine_6b16d0(void* first, void* middle, void* last) {
    unsigned char* const front = static_cast<unsigned char*>(first);
    unsigned char* const centre = static_cast<unsigned char*>(middle);
    unsigned char* const back = static_cast<unsigned char*>(last);

    const int count = static_cast<int>(back - front) / 48;
    if (count <= 0x28) {
        ::nfs::Named<SortThreeFn>(&::nfs::car::SortThree_6a6b40)(front, centre, back);
        return;
    }

    const int step = (count + 1) / 8;
    const int one = step * 48;
    const int two = step * 96;

    ::nfs::Named<SortThreeFn>(&::nfs::car::SortThree_6a6b40)(front, front + one, front + two);
    ::nfs::Named<SortThreeFn>(&::nfs::car::SortThree_6a6b40)(centre - one, centre, centre + one);
    ::nfs::Named<SortThreeFn>(&::nfs::car::SortThree_6a6b40)(back - two, back - one, back);
    ::nfs::Named<SortThreeFn>(&::nfs::car::SortThree_6a6b40)(front + one, centre, back - one);
}

}  // namespace nfs::stl

namespace nfs::stl {
// 0x007094C0. The median of nine for a forty-four byte element: the outer half
// of the STL's `_Median`, which for a long enough range takes the median of
// three medians instead of the median of the three ends. The eighth of the
// range is counted in elements and turned back into bytes twice over, once at
// forty-four and once at eighty-eight, which is how the original spells it and
// why there are two multiplications and not a doubling.
void MedianOfNine_7094c0(void* first, void* middle, void* last) {
    using MedianFn = void(void*, void*, void*);
    constexpr unsigned kMedian = 0x007070d0u;

    unsigned char* const low = static_cast<unsigned char*>(first);
    unsigned char* const mid = static_cast<unsigned char*>(middle);
    unsigned char* const high = static_cast<unsigned char*>(last);

    const int count = static_cast<int>((high - low) / 0x2c);
    if (count <= 0x28) {
        ::nfs::CodeAt<MedianFn>(kMedian)(low, mid, high);
        return;
    }

    const int step = (count + 1) / 8;
    const int stride = step * 0x2c;
    const int twice = step * 0x58;
    ::nfs::CodeAt<MedianFn>(kMedian)(low, low + stride, low + twice);
    ::nfs::CodeAt<MedianFn>(kMedian)(mid - stride, mid, mid + stride);
    ::nfs::CodeAt<MedianFn>(kMedian)(high - twice, high - stride, high);
    ::nfs::CodeAt<MedianFn>(kMedian)(low + stride, mid, high - stride);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x006b16d0, nfs::stl::MedianOfNine_6b16d0);
NFS_DIAGNOSTIC_CODE(0x006b16d0, nfs::stl::MedianOfNine_6b16d0);
NFS_BIND_CODE(0x007094c0, nfs::stl::MedianOfNine_7094c0);
NFS_DIAGNOSTIC_CODE(0x007094c0, nfs::stl::MedianOfNine_7094c0);
