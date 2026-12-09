#include "game/containers/key_partition.h"
#include "game/memory/heap/ref_counted_node_heap.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/hash.h"
#include "game/attrib/instances/attrib.h"
#include "game/attrib/database/chunk.h"
#include "game/memory/allocation/heap.h"
#include "game/memory/pools/objpool.h"
#include "game/race/legacy/gmanager.h"
#include "game/string/string.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.




namespace nfs::stl {

void Ninther_5d4fe0(memory::RefNode** first, memory::RefNode** middle,
                    memory::RefNode** last);

}  // namespace nfs::stl

namespace nfs::sweep27 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

// The ordering key of the pointer sorts, written out by the original as a
// subtraction from 0xFF8 on both sides of every compare.
unsigned MeasureKey(const memory::RefNode* node) {
    return 0xff8u - node->measure;
}

// Shared-block slot swaps use the heap owner; the independent rotate
// retains its existing provider boundary.
using RotateRefsFn = void(memory::RefNode**, memory::RefNode**,
                          memory::RefNode**, void*, void*);

void SwapRefs(memory::RefNode** left, memory::RefNode** right) {
    memory::RefCountedNodeHeap::Swap(left, right);
}

void RotateRefs(memory::RefNode** first, memory::RefNode** middle,
                memory::RefNode** last) {
    ::nfs::CodeAt<RotateRefsFn>(0x005d1d60u)(first, middle, last, nullptr, nullptr);
}

}  // namespace

// ---------------------------------------------------------------------------
// The pointer sort: the second half of the one game/stl/vectors/vector.cpp opened.

// The two ends of the equal run the partition reports. MSVC returns the pair
// through a hidden first argument.
struct RefRange {
    memory::RefNode** first;   // +0x00
    memory::RefNode** second;  // +0x04
};

// 0x005D5660. `_Unguarded_partition` over the refcounted pointers, the
// three-way one: the run of elements EQUAL to the pivot stays together in the
// middle and both of its ends come back, which is what lets the caller recurse
// into two ranges and leave the middle alone. That is why every comparison
// appears twice -- `ja` and then `jb` off the same flags. The shape is spelled
// out in full at the top of game/stl/legacy/partition.cpp; only the element type and
// the key differ here.
//
// The median is Ninther_5d4fe0, which is ours and is reached by name. The
// original writes the first end before the second, the other way round from
// the eight-byte instantiation next door.
__attribute__((always_inline)) static inline void PartitionRefs_5d5660(RefRange* result, memory::RefNode** first,
                          memory::RefNode** last) {
    memory::RefNode** const mid = first + (last - first) / 2;
    stl::Ninther_5d4fe0(first, mid, last - 1);

    memory::RefNode** pfirst = mid;
    memory::RefNode** plast = mid + 1;
    while (first < pfirst && MeasureKey(*(pfirst - 1)) == MeasureKey(*pfirst)) {
        --pfirst;
    }
    while (plast < last && MeasureKey(*plast) == MeasureKey(*pfirst)) {
        ++plast;
    }

    memory::RefNode** gfirst = plast;
    memory::RefNode** glast = pfirst;
    for (;;) {
        for (; gfirst < last; ++gfirst) {
            if (MeasureKey(*pfirst) < MeasureKey(*gfirst)) {
                continue;
            }
            if (MeasureKey(*gfirst) < MeasureKey(*pfirst)) {
                break;
            }
            SwapRefs(plast, gfirst);
            ++plast;
        }
        for (; first < glast; --glast) {
            if (MeasureKey(*(glast - 1)) < MeasureKey(*pfirst)) {
                continue;
            }
            if (MeasureKey(*pfirst) < MeasureKey(*(glast - 1))) {
                break;
            }
            --pfirst;
            SwapRefs(pfirst, glast - 1);
        }
        if (glast == first && gfirst == last) {
            reinterpret_cast<containers::PartitionRun*>(result)->first =
                reinterpret_cast<std::uintptr_t>(pfirst);
            reinterpret_cast<containers::PartitionRun*>(result)->last =
                reinterpret_cast<std::uintptr_t>(plast);
            return;
        }
        if (glast == first) {
            if (plast != gfirst) {
                SwapRefs(pfirst, plast);
            }
            ++plast;
            SwapRefs(pfirst, gfirst);
            ++pfirst;
            ++gfirst;
        } else if (gfirst == last) {
            --glast;
            --pfirst;
            if (glast != pfirst) {
                SwapRefs(glast, pfirst);
            }
            --plast;
            SwapRefs(pfirst, plast);
        } else {
            --glast;
            SwapRefs(gfirst, glast);
            ++gfirst;
        }
    }
}

// 0x005D5830. The insertion sort the same introsort falls back to on short
// ranges, and the reason `_Rotate` is here at all: an element that belongs
// further forward is not copied down one slot at a time, it is rotated into
// place in one call.
//
// The backward scan reads one element BELOW the position it is testing, with
// no bound of its own -- that is the `_Unguarded` in the name. It is safe only
// because the branch above it has already taken the case where the element
// sorts before the very first, and that branch rotates against `first`
// directly. The two `==` guards the original spells before each rotate cannot
// be true here (`next` is at least `first + 1`, and `next + 1` is never
// `next`); the first is written out, the second is not, because a compiler
// sees through it and warns.
__attribute__((always_inline)) static inline void InsertionSortRefs_5d5830(memory::RefNode** first, memory::RefNode** last) {
    if (first == last) {
        return;
    }
    memory::RefNode** next = first + 1;
    if (next == last) {
        return;
    }
    for (; next != last; ++next) {
        const unsigned key = MeasureKey(*next);
        if (key < MeasureKey(*first)) {
            if (first == next) {
                continue;
            }
            RotateRefs(first, next, next + 1);
            continue;
        }
        memory::RefNode** scan = next - 1;
        if (key >= MeasureKey(*scan)) {
            continue;
        }
        memory::RefNode** hole = scan;
        for (;;) {
            const memory::RefNode* const previous = *(scan - 1);
            hole = scan;
            --scan;
            if (key >= MeasureKey(previous)) {
                break;
            }
        }
        if (hole == next) {
            continue;
        }
        RotateRefs(hole, next, next + 1);
    }
}

}  // namespace nfs::sweep27

namespace nfs::containers {
PartitionRun* KeyPartition::SharedBlocks(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    sweep27::PartitionRefs_5d5660(reinterpret_cast<sweep27::RefRange*>(result),
        reinterpret_cast<memory::RefNode**>(first), reinterpret_cast<memory::RefNode**>(last));
    return result;
}
void KeyPartition::InsertSharedBlocks(unsigned char* first, unsigned char* last) {
    sweep27::InsertionSortRefs_5d5830(reinterpret_cast<memory::RefNode**>(first), reinterpret_cast<memory::RefNode**>(last));
}
}  // namespace nfs::containers


NFS_BIND_CODE(0x005d5660, nfs::containers::KeyPartition::SharedBlocks);
NFS_DIAGNOSTIC_CODE(0x005d5660, nfs::containers::KeyPartition::SharedBlocks);
NFS_BIND_CODE(0x005d5830, nfs::containers::KeyPartition::InsertSharedBlocks);
NFS_DIAGNOSTIC_CODE(0x005d5830, nfs::containers::KeyPartition::InsertSharedBlocks);
