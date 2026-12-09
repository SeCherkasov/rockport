#include "game/containers/key_partition.h"
#include "game/containers/key_heap_ordering.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/memory/allocation/heap.h"
#include "game/stl/legacy/nodetraits.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void MedianOfNineSigned(int* first, int* mid, int* last);
}  // namespace nfs::stl



// The tail of one translation unit, between 0x0072E570 and 0x0072ED80.
//
// Three of the bodies are std::sort's helpers for an array of ints -- the
// partition, the insertion sort and the heap sort -- laid down beside the
// introsort loop at 0x0072EED0 that calls them. That loop is ours already, in
// stl/sort.cpp, and it reaches all three by address; so these three carry no
// replacement, and the paragraph above each says so again where it matters.
// The fourth heap helper, 0x0072E750, is the pop that no one calls, and it is
// hooked.
//
// The remaining owner-free body covers hierarchy lookup. SkidClan owns its
// global pool protocol; TrackStreamer storage and load dispatch have dedicated
// owners under world/streaming. Their old mixed bodies are retired here.


namespace nfs::stl {
// rotate.cpp, cdecl, hooked onto 0x00726630 there.
void RotateWords(void* first, void* middle, void* last);
}  // namespace nfs::stl

namespace nfs::world {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

void Swap(int* left, int* right) {
    const int value = *left;
    *left = *right;
    *right = value;
}

// 0x0072D2B0, cdecl: the median of three, or of nine when the range is longer
// than forty elements. It leaves the median in the middle position. Still the
// game's.
void Median(int* first, int* mid, int* last) {
    ::nfs::CodeAt<void(int*, int*, int*)>(0x0072d2b0u)(first, mid, last);
}


}  // namespace

// What the partition hands back: the two ends of the run of elements equal to
// the pivot. MSVC returns it through a hidden first argument and leaves that
// same pointer in eax. It sits at namespace scope rather than in the anonymous
// one above, or the function returning it would have internal linkage.
struct Pivot {
    int* first;   // +0x00
    int* second;  // +0x04
};

// ------------------------------------------------------------- sort --------

// 0x0072E570. _Unguarded_partition for four-byte signed elements: take the
// median of first, middle and last-1 as the pivot, then grow a run of elements
// equal to it outward from the middle while the two gaps close in on it from
// both ends. Equal elements are swapped into the run rather than left where
// they are, which is why the answer is a pair and not a point.
//
// The introsort loop that calls it, 0x0072EED0, is ours in stl/sort.cpp and
// reaches it by address, the way the original does; that call names the code
// that lives here -- `CodeAt`, not `OriginalAt`.
__attribute__((always_inline)) static inline Pivot* Partition_72e570(Pivot* result, int* first, int* last) {
    int* const mid = first + (last - first) / 2;
    Median(first, mid, last - 1);

    // The run of equals around the pivot, opened as wide as the neighbours of
    // the median already allow.
    int* pfirst = mid;
    int* plast = pfirst + 1;
    while (first < pfirst && !(pfirst[-1] < *pfirst) && !(*pfirst < pfirst[-1])) {
        --pfirst;
    }
    while (plast < last && !(*plast < *pfirst) && !(*pfirst < *plast)) {
        ++plast;
    }

    // The two gaps. gfirst walks up from the end of the run, glast walks down
    // from its start, and each stops on an element that belongs on the far
    // side of the pivot.
    int* gfirst = plast;
    int* glast = pfirst;

    for (;;) {
        for (; gfirst < last; ++gfirst) {
            if (*pfirst < *gfirst) {
                continue;
            }
            if (*gfirst < *pfirst) {
                break;
            }
            Swap(plast, gfirst);
            ++plast;
        }
        for (; first < glast; --glast) {
            if (glast[-1] < *pfirst) {
                continue;
            }
            if (*pfirst < glast[-1]) {
                break;
            }
            --pfirst;
            Swap(pfirst, glast - 1);
        }

        if (glast == first) {
            if (gfirst == last) {
                reinterpret_cast<containers::PartitionRun*>(result)->last =
                reinterpret_cast<std::uintptr_t>(plast);
                reinterpret_cast<containers::PartitionRun*>(result)->first =
                reinterpret_cast<std::uintptr_t>(pfirst);
                return result;
            }
            // No room below: roll the whole run one place up.
            if (plast != gfirst) {
                Swap(pfirst, plast);
            }
            ++plast;
            Swap(pfirst, gfirst);
            ++pfirst;
            ++gfirst;
        } else {
            --glast;
            if (gfirst == last) {
                // No room above: roll the run one place down.
                --pfirst;
                if (glast != pfirst) {
                    Swap(glast, pfirst);
                }
                --plast;
                Swap(pfirst, plast);
            } else {
                Swap(gfirst, glast);
                ++gfirst;
            }
        }
    }
}

// 0x0072E6E0. _Insertion_sort for the same elements. For every position after
// the first, find where the element belongs and rotate the range between the
// two by one place; the walk backwards is unguarded because the case of an
// element smaller than the whole range is taken separately, with the target
// set to the front.
//
// The two equality tests before the rotate are the original's, and one of them
// can never fire: the middle and the last of the three are always one element
// apart. They are written out because they are there.
//
// The hook for this address stands in stl/insertion.cpp
// (`nfs::stl::InsertionSortWords`); the body here is a second reading of the
// same code and carries none of its own. stl/sort.cpp reaches the address the
// way the original does, and names the code that lives there -- `CodeAt`.
void InsertionSort_72e6e0(int* first, int* last) {
    if (first == last) {
        return;
    }
    for (int* next = first + 1; next != last; ++next) {
        int* const next1 = next + 1;
        const int value = *next;
        int* hole;
        if (value < *first) {
            hole = first;
        } else {
            hole = next - 1;
            if (!(value < *hole)) {
                continue;
            }
            while (value < hole[-1]) {
                --hole;
            }
        }
        if (hole != next && next != next1) {
            stl::RotateWords(hole, next, next1);
        }
    }
}

// --------------------------------------------------------- controller ------

// 0x0072E9B0. Look a key up in the map at 0x009AA4C4 and answer with the word
// the node keeps past the key, or with zero when the key is not there. The
// original builds the iterator on its own stack and compares it with the map's
// sentinel at 0x009AA4C8, which is the map's own head field.
unsigned FindSceneryHeirarchyByName(unsigned key) {
    auto* const tree = reinterpret_cast<stl::TreeOf<stl::Node18>*>(NFS_AT_INT(bss_009AA4C4));
    stl::NodeOf<stl::Node18>* found = nullptr;
    stl::Find<stl::Node18>(tree, &found, &key);
    if (found == tree->head) {
        return 0;
    }
    return found->value.rest[0];
}




}  // namespace nfs::world

namespace nfs::containers {
PartitionRun* KeyPartition::Relocations(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    world::Partition_72e570(reinterpret_cast<world::Pivot*>(result),
        reinterpret_cast<int*>(first), reinterpret_cast<int*>(last));
    return result;
}
}  // namespace nfs::containers


NFS_BIND_CODE(0x0072e570, nfs::containers::KeyPartition::Relocations);
NFS_DIAGNOSTIC_CODE(0x0072e570, nfs::containers::KeyPartition::Relocations);
NFS_BIND_CODE(0x0072e9b0, nfs::world::FindSceneryHeirarchyByName);
NFS_DIAGNOSTIC_CODE(0x0072e9b0, nfs::world::FindSceneryHeirarchyByName);
