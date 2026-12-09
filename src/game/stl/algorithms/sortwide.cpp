#include "game/attrib/instances/attrib.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::stl {

// 0x0070FD80 and 0x006B9260. std::sort's introsort loop (_Sort) over
// 44- and 48-byte elements, cdecl, `ret`; the same loop as stl/sort.cpp,
// but the element size is not a power of two, so every count is a signed
// division by it. Partition answers through a hidden first argument,
// make_heap takes two zero words more. The recursion goes through the
// address, as the original's `call` to itself does. Its second count test
// on the way into the heap sort can never fire and is not reproduced.
struct SortWidePivot {
    unsigned char* first;
    unsigned char* second;
};
using SortWidePartitionFn = void(SortWidePivot* result, unsigned char* first,
                                 unsigned char* last);
using SortWideRangeFn = void(unsigned char* first, unsigned char* last);
using SortWideHeapFn = void(unsigned char* first, unsigned char* last, int,
                            int);
using SortWideSelfFn = void(unsigned char* first, unsigned char* last,
                            int ideal);

template <int kSize>
int SortWideCount(const unsigned char* first, const unsigned char* last) {
    return static_cast<int>(last - first) / kSize;
}

// One instantiation: element size, itself, partition, insertion sort,
// make_heap and sort_heap.
template <int kSize, unsigned kSelf, unsigned kPartition,
          unsigned kInsertion, unsigned kMakeHeap, unsigned kSortHeap>
void SortWide(unsigned char* first, unsigned char* last, int ideal) {
    int count = SortWideCount<kSize>(first, last);
    while (count > 32) {
        if (ideal <= 0) {
            if (SortWideCount<kSize>(first, last) > 1)
                CodeAt<SortWideHeapFn>(kMakeHeap)(first, last, 0, 0);
            CodeAt<SortWideRangeFn>(kSortHeap)(first, last);
            return;
        }
        SortWidePivot pivot;
        CodeAt<SortWidePartitionFn>(kPartition)(&pivot, first, last);
        const int half = ideal / 2;
        ideal = half + half / 2;
        if (SortWideCount<kSize>(first, pivot.first) <
            SortWideCount<kSize>(pivot.second, last)) {
            CodeAt<SortWideSelfFn>(kSelf)(first, pivot.first, ideal);
            first = pivot.second;
        } else {
            CodeAt<SortWideSelfFn>(kSelf)(pivot.second, last, ideal);
            last = pivot.first;
        }
        count = SortWideCount<kSize>(first, last);
    }
    if (count > 1) CodeAt<SortWideRangeFn>(kInsertion)(first, last);
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0070fd80,
            nfs::stl::SortWide<44, 0x0070fd80u, 0x0070bc70u, 0x0070e1a0u,
                               0x0070c0f0u, 0x0070f070u>);
NFS_DIAGNOSTIC_CODE(0x0070fd80,
            nfs::stl::SortWide<44, 0x0070fd80u, 0x0070bc70u, 0x0070e1a0u,
                               0x0070c0f0u, 0x0070f070u>);
NFS_BIND_CODE(0x006b9260,
            nfs::stl::SortWide<48, 0x006b9260u, 0x006b50e0u, 0x006b54b0u,
                               0x006b1770u, 0x006b7570u>);
NFS_DIAGNOSTIC_CODE(0x006b9260,
            nfs::stl::SortWide<48, 0x006b9260u, 0x006b50e0u, 0x006b54b0u,
                               0x006b1770u, 0x006b7570u>);
