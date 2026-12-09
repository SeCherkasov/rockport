#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

namespace nfs::stl {
void MedianOfNine_7094c0(void* first, void* middle, void* last);;
using MedianOfNine_7094c0Fn = void(void* first, void* middle, void* last);;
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
struct Element70bc70 {
    unsigned words[11];
};

// The pair of iterators the partition answers with, as an out-parameter and
// not as a return by value: MSVC leaves the hidden pointer for the caller to
// drop and GCC's i386 convention makes the callee drop it -- `ret $4` where
// the original has `ret`. Handing it back in eax is what the original does.
struct IteratorPair70bc70 {
    Element70bc70* first;
    Element70bc70* second;
};
namespace {

// A forty-four byte element of the array 0x0070BC70 sorts, and the one word of
// it the ordering looks at. The original swaps elements with three `rep movsd`
// runs of eleven words through a stack buffer; that is written here as the one
// instruction it is, because at -O3 a loop or a struct assignment of this size
// turns into a call to memcpy and the original makes no call there.
using Element = Element70bc70;
using IteratorPair = IteratorPair70bc70;

inline unsigned Key(const Element* element) {
    return element->words[9];
}

inline bool Below(const Element* left, const Element* right) {
    return Key(left) < Key(right);
}

inline void CopyWords(void* destination, const void* source, unsigned count) {
    __asm__ volatile("rep movsl"
                     : "+D"(destination), "+S"(source), "+c"(count)
                     :
                     : "memory", "cc");
}

inline void SwapElements(Element* left, Element* right) {
    Element temporary;
    CopyWords(&temporary, left, 11);
    CopyWords(left, right, 11);
    CopyWords(right, &temporary, 11);
}

// 0x007094C0, the median of three the partition opens with.
using MedianFn = void(Element*, Element*, Element*);

}  // namespace

// ---------------------------------------------------------------------------
// 0x0070BC70 -- the three-way partition of a sort over forty-four byte
// elements ordered by the unsigned word at +0x24.
//
// This is the C++ library's own unguarded partition, instantiated for a second
// element type; 0x006E2320 in band65a470.cpp is the same shape over eight-byte
// elements and carries the same reading. The median of the first, middle and
// last element is put in the middle by 0x007094C0; the run of elements equal
// to it is grown outward as far as the neighbours are equal; then two scans
// walk inward, swapping into the equal run whatever equals the pivot and
// breaking on the first element on the wrong side. When both scans have
// stopped short, one element from each side is exchanged and the scans go
// again; when only one of them has stopped short, the equal run is rotated a
// place towards the end that still has room. The two ends of the equal run
// come back in the pair.
//
// The middle is `first + (last - first) / 2` with the division truncated
// towards zero, which is what MSVC's magic multiply plus the sign correction
// computes and what C++ pointer arithmetic gives.
//
// Nothing here reads or writes outside [first, last).
IteratorPair* Partition_70bc70(IteratorPair* result, Element* first,
                               Element* last) {
    Element* const middle = first + (last - first) / 2;
    ::nfs::Named<::nfs::stl::MedianOfNine_7094c0Fn>(&::nfs::stl::MedianOfNine_7094c0)(first, middle, last - 1);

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

NFS_BIND_CODE(0x0070bc70, nfs::stl::Partition_70bc70);
NFS_DIAGNOSTIC_CODE(0x0070bc70, nfs::stl::Partition_70bc70);
