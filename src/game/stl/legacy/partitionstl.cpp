#include "game/containers/key_partition.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::stl {
void* NintherPairs_6ddad0(void* first, void* mid, void* last);;
using NintherPairs_6ddad0Fn = void*(void* first, void* mid, void* last);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



// Bodies of zSim.obj that have no file of their own yet.

namespace nfs::stl {

// The element and the iterator pair below stand outside the anonymous
// namespace on purpose. A replacement whose argument types have internal
// linkage gets internal linkage itself: the hook still stands, because it is
// taken by address, but `make abi` then says the symbol is not in the module,
// `make regs` counts it as skipped, and the body falls out of every check at
// once. The names carry the address so that the three copies of this template
// in the batch do not collide across translation units.
//
// The element the partition below moves: eight bytes, ordered on the second
// word first and the first word second, both unsigned. That is the ordering of
// a little-endian unsigned 64-bit number, and it is written out a word at a
// time here because a word at a time is how the original compares it.
struct Element6e2320 {
    unsigned low;
    unsigned high;
};

// The pair of iterators the partition answers with. It is written as an
// out-parameter and not as a return by value on purpose: MSVC leaves the
// hidden pointer for the caller to drop, and GCC's i386 convention makes the
// callee drop it -- `ret $4` where the original has `ret`. Passing it as an
// ordinary first argument and handing it back in eax is what the original
// does and costs nothing.
struct IteratorPair6e2320 {
    Element6e2320* first;
    Element6e2320* second;
};
namespace {

using Element = Element6e2320;
using IteratorPair = IteratorPair6e2320;

inline bool Below(const Element* left, const Element* right) {
    if (left->high != right->high) {
        return left->high < right->high;
    }
    return left->low < right->low;
}

inline void SwapElements(Element* left, Element* right) {
    const unsigned low = left->low;
    const unsigned high = left->high;
    left->low = right->low;
    left->high = right->high;
    right->low = low;
    right->high = high;
}

// 0x006DDAD0, the median-of-three (or of nine, for a long enough range) the
// partition opens with.
using MedianFn = void* (Element*, Element*, Element*);

}  // namespace

// ---------------------------------------------------------------------------
// 0x006E2320. The three-way partition of a sort over eight-byte elements: the
// range is split into the run that is below the pivot, the run that equals it
// and the run above, and the two ends of the equal run come back in the pair.
//
// This is one instantiation of the library's own unguarded partition, and it
// is written here the way its shape reads rather than the way the registers
// fall, because the shape is what has to be right. The median of the first,
// middle and last element is put in the middle by 0x006DDAD0; the equal run is
// grown outward from there as far as the neighbours are equal; then the two
// scans walk inward, swapping into the equal run whatever equals the pivot and
// breaking on the first element on the wrong side. When both scans have
// stopped short, one element from each side is exchanged and the scans go
// again; when only one of them has stopped short, the equal run is rotated a
// place towards the end that still has room.
//
// The comparison is on the second word first, then the first, both unsigned --
// the ordering of a little-endian 64-bit number. Nothing here reads or writes
// outside [first, last).
__attribute__((always_inline)) static inline IteratorPair* Partition_6e2320(IteratorPair* result, Element* first,
                               Element* last) {
    Element* const middle = first + (last - first) / 2;
    ::nfs::Named<::nfs::stl::NintherPairs_6ddad0Fn>(&::nfs::stl::NintherPairs_6ddad0)(first, middle, last - 1);

    Element* pivotFirst = middle;
    Element* pivotLast = middle + 1;

    while (first < pivotFirst && !Below(pivotFirst - 1, pivotFirst) &&
           !Below(pivotFirst, pivotFirst - 1)) {
        --pivotFirst;
    }
    while (pivotLast < last && !Below(pivotLast, pivotFirst) &&
           !Below(pivotFirst, pivotLast)) {
        ++pivotLast;
    }

    Element* scanUp = pivotLast;
    Element* scanDown = pivotFirst;

    for (;;) {
        for (; scanUp < last; ++scanUp) {
            if (Below(pivotFirst, scanUp)) {
                continue;
            }
            if (Below(scanUp, pivotFirst)) {
                break;
            }
            SwapElements(pivotLast, scanUp);
            ++pivotLast;
        }
        for (; first < scanDown; --scanDown) {
            if (Below(scanDown - 1, pivotFirst)) {
                continue;
            }
            if (Below(pivotFirst, scanDown - 1)) {
                break;
            }
            --pivotFirst;
            SwapElements(pivotFirst, scanDown - 1);
        }

        if (scanDown == first && scanUp == last) {
            reinterpret_cast<containers::PartitionRun*>(result)->last =
                reinterpret_cast<std::uintptr_t>(pivotLast);
            reinterpret_cast<containers::PartitionRun*>(result)->first =
                reinterpret_cast<std::uintptr_t>(pivotFirst);
            return result;
        }

        if (scanDown == first) {
            // No room at the bottom: roll the equal run one place up.
            if (pivotLast != scanUp) {
                SwapElements(pivotFirst, pivotLast);
            }
            ++pivotLast;
            SwapElements(pivotFirst, scanUp);
            ++pivotFirst;
            ++scanUp;
        } else {
            // The lower scan steps back in both of the remaining arms, and the
            // original takes that step before it tells them apart.
            --scanDown;
            if (scanUp == last) {
                // No room at the top: roll the equal run one place down.
                --pivotFirst;
                if (scanDown != pivotFirst) {
                    SwapElements(scanDown, pivotFirst);
                }
                --pivotLast;
                SwapElements(pivotFirst, pivotLast);
            } else {
                SwapElements(scanUp, scanDown);
                ++scanUp;
            }
        }
    }
}

}  // namespace nfs::stl

namespace nfs::containers {
PartitionRun* KeyPartition::EffectDrawRecords(PartitionRun* result, unsigned char* first,
                                        unsigned char* last) {
    stl::Partition_6e2320(reinterpret_cast<stl::IteratorPair6e2320*>(result),
        reinterpret_cast<stl::Element6e2320*>(first), reinterpret_cast<stl::Element6e2320*>(last));
    return result;
}
}  // namespace nfs::containers


NFS_BIND_CODE(0x006e2320, nfs::containers::KeyPartition::EffectDrawRecords);
NFS_DIAGNOSTIC_CODE(0x006e2320, nfs::containers::KeyPartition::EffectDrawRecords);
