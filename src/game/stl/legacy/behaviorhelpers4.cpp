#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

namespace nfs::stl {
void MedianOfNine_6b16d0(void* first, void* middle, void* last);;
using MedianOfNine_6b16d0Fn = void(void* first, void* middle, void* last);;
}  // namespace nfs::stl

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
}  // namespace nfs::stl



namespace nfs::stl {

// The element and the iterator pair below stand outside the anonymous
// namespace on purpose. A replacement whose argument types have internal
// linkage gets internal linkage itself: the hook still stands, because it is
// taken by address, but `make abi` then says the symbol is not in the module,
// `make regs` counts it as skipped, and the body falls out of every check at
// once. The names carry the address so that the three copies of this template
// in the batch do not collide across translation units.
//
// A forty-eight byte element of the array 0x006B50E0 partitions. The key is
// the float at +0x1C; it is spelled as a member of that type rather than as a
// word read back through a float, so that no access in this file reads one
// place through two types.
struct Element6b50e0 {
    unsigned head[7];
    float key;
    unsigned tail[4];
};

// The pair of iterators the partition answers with, as an out-parameter and
// not as a return by value: MSVC leaves the hidden pointer for the caller to
// drop and GCC's i386 convention makes the callee drop it -- `ret $4` where
// the original has a bare `ret`. Handing it back in eax is what the original
// does.
struct IteratorPair6b50e0 {
    Element6b50e0* first;
    Element6b50e0* second;
};
namespace {

using Element = Element6b50e0;
using IteratorPair = IteratorPair6b50e0;

// The ordering is *descending*: the original's predicate is `fld a; fcomp b`
// with `je` on "a greater than b", so the element that comes first is the one
// with the larger key. A NaN key is neither greater nor less, and `>` answers
// the same way `fcomp` does.
inline bool Precedes(const Element* left, const Element* right) {
    return left->key > right->key;
}

inline void CopyWords(void* destination, const void* source, unsigned count) {
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory", "cc");
}

// The original swaps through a forty-eight byte stack buffer with three
// `rep movsd` runs of twelve words -- and keeps six such buffers, one per swap
// site, because MSVC did not merge them. Written here as the one instruction
// it is: at -O3 a struct assignment of this size becomes a call to memcpy and
// the original makes no call there.
inline void SwapElements(Element* left, Element* right) {
    Element temporary;
    CopyWords(&temporary, left, 12);
    CopyWords(left, right, 12);
    CopyWords(right, &temporary, 12);
}

// 0x006B16D0, the median of three the partition opens with.
using MedianFn = void(Element*, Element*, Element*);

}  // namespace

// ---------------------------------------------------------------------------
// 0x006B50E0 -- MSVC 7.1's `_Unguarded_partition` over forty-eight byte
// elements ordered by the float at +0x1C, descending.
//
// The shape is the library's and is worth stating once more, because nothing
// about it is guessable from the disassembly alone. The pivot is not a single
// element but a run of equal ones: the median of three is placed in the middle,
// then the run is grown downwards while the element below it compares equal and
// upwards while the element above it does. Two scans then walk outwards from
// the ends of that run, and every element that compares equal to the pivot is
// folded into the run as it is met rather than being left where it is. What
// comes back is the pair of iterators that bound the run.
//
// The original unrolls the upward growth four elements at a time -- the four
// keys at +0x1C, +0x4C, +0x7C and +0xAC of one stride are the same field of
// four consecutive elements, and the four exits add 0x00, 0x30, 0x60 and 0x90.
// That is unrolling and not meaning, and it is written here as the loop it is.
//
// The hidden result pointer is taken as an explicit first parameter and given
// back in eax: the original's `ret` is bare, so the *caller* drops that
// pointer, which is the opposite of what GCC's i386 convention would do for a
// struct returned by value.
IteratorPair* Partition_6b50e0(IteratorPair* result, Element* first,
                               Element* last) {
    Element* const middle = first + (last - first) / 2;
    ::nfs::Named<::nfs::stl::MedianOfNine_6b16d0Fn>(&::nfs::stl::MedianOfNine_6b16d0)(first, middle, last - 1);

    Element* pivotFirst = middle;
    Element* pivotLast = middle + 1;

    while (first < pivotFirst && !Precedes(pivotFirst - 1, pivotFirst) &&
           !Precedes(pivotFirst, pivotFirst - 1)) {
        --pivotFirst;
    }
    while (pivotLast < last && !Precedes(pivotLast, pivotFirst) &&
           !Precedes(pivotFirst, pivotLast)) {
        ++pivotLast;
    }

    Element* scanUp = pivotLast;
    Element* scanDown = pivotFirst;

    for (;;) {
        for (; scanUp < last; ++scanUp) {
            if (Precedes(pivotFirst, scanUp)) {
                continue;
            }
            if (Precedes(scanUp, pivotFirst)) {
                break;
            }
            SwapElements(pivotLast, scanUp);
            ++pivotLast;
        }
        for (; first < scanDown; --scanDown) {
            if (Precedes(scanDown - 1, pivotFirst)) {
                continue;
            }
            if (Precedes(pivotFirst, scanDown - 1)) {
                break;
            }
            --pivotFirst;
            SwapElements(pivotFirst, scanDown - 1);
        }

        if (scanDown == first && scanUp == last) {
            result->first = pivotFirst;
            result->second = pivotLast;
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

NFS_BIND_CODE(0x006b50e0, nfs::stl::Partition_6b50e0);
NFS_DIAGNOSTIC_CODE(0x006b50e0, nfs::stl::Partition_6b50e0);
