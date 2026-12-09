#include "game/containers/predicate_word_ordering.h"
#include "game/stl/algorithms/range_rotation.h"
#include "core/hook.h"

// The comparator half of the sort: _Insertion_sort and _Sort with a predicate
// passed in, four instantiations of each. The bodies without a predicate are in
// stl/sort.cpp and stl/insertion.cpp; these are the same source with every
// comparison turned into a call.
//
// MSVC 7.1's <algorithm>, and the two read as they are written there:
//
//     template<class _BidIt, class _Pr>
//     void _Insertion_sort(_BidIt _First, _BidIt _Last, _Pr _Pred) {
//         if (_First != _Last)
//             for (_BidIt _Next = _First; ++_Next != _Last; ) {
//                 _BidIt _Next1 = _Next, _Next2 = _Next; ++_Next2;
//                 if (_Pred(*_Next, *_First))
//                     rotate(_First, _Next, _Next2);
//                 else if (_Pred(*_Next, *--_Next1))
//                     rotate(_Unguarded_linear(_Next1, *_Next, _Pred),
//                            _Next, _Next2);
//             }
//     }
//
// Three things about it are worth saying, because none of them are accidents
// of code generation.
//
// The inner walk has no test against `first`. It cannot run off the front:
// the branch is only reached when `*first <= *next`, and that element is the
// sentinel that stops it. Writing the guard in would be a test the original
// does not have.
//
// `next != next2` can never be false -- next2 is next + 1 -- and the original
// tests it anyway, at both call sites. It is the guard inside `rotate()`,
// inlined along with the rest of the wrapper, and it is here for the same
// reason the mask in stl/sort.cpp is: because the original spells it out.
//
// All four insertion-sort copies rotate words through the typed owner.

namespace nfs::stl {

// One body for all four copies; the template argument records the original
// kernel address only. Calls use the shared typed word-range owner.
template <unsigned Rotate>
void InsertionSortPred(unsigned* first, unsigned* last, WordOrderPredicate* less) {
    if (first == last) {
        return;
    }
    unsigned* next = first + 1;
    if (next == last) {
        return;
    }

    do {
        unsigned* const next2 = next + 1;
        if (less(*next, *first) != 0) {
            // The new element belongs at the very front.
            if (first != next && next != next2) {
                (void)RotateWordRange(first, next, next2);
            }
        } else if (less(*next, *(next - 1)) != 0) {
            // _Unguarded_linear: walk back while the element is smaller. The
            // element at `first` cannot be passed -- the branch above is what
            // says so.
            unsigned* hole = next - 1;
            while (less(*next, *(hole - 1)) != 0) {
                --hole;
            }
            if (hole != next && next != next2) {
                (void)RotateWordRange(hole, next, next2);
            }
        }
        next = next2;
    } while (next != last);
}

// The introsort loop, four bytes to the element in all four copies. The shape
// is the one in stl/sort.cpp and the comment there carries the reasoning; the
// only difference is the comparator threaded through every call.
template <unsigned Med3, unsigned PushHeap, unsigned Rotate>
void SortPred(unsigned* first, unsigned* last, int ideal, WordOrderPredicate* less) {
    int count = static_cast<int>(reinterpret_cast<unsigned char*>(last) -
                                 reinterpret_cast<unsigned char*>(first)) >>
                2;
    while (count > 32) {
        if (ideal <= 0) {
            if (((reinterpret_cast<unsigned char*>(last) -
                  reinterpret_cast<unsigned char*>(first)) &
                 ~3) > 4) {
                MakeHeapPred<PushHeap>(first, last, less);
            }
            SortHeapPred<PushHeap>(first, last, less);
            return;
        }

        PredicatePartitionRun pivot;
        UnguardedPartitionPred<Med3>(&pivot, first, last, less);

        // _Ideal / 2 + _Ideal / 4, computed as the original computes it: the
        // halving happens first and the quarter is a half of the result.
        const int half = ideal / 2;
        ideal = half + half / 2;

        unsigned* const mid_first = reinterpret_cast<unsigned*>(pivot.first);
        unsigned* const mid_second = reinterpret_cast<unsigned*>(pivot.second);
        if (((pivot.first - reinterpret_cast<unsigned char*>(first)) & ~3) <
            ((reinterpret_cast<unsigned char*>(last) - pivot.second) & ~3)) {
            SortPred<Med3, PushHeap, Rotate>(
                first, mid_first, ideal, less);
            first = mid_second;
        } else {
            SortPred<Med3, PushHeap, Rotate>(
                mid_second, last, ideal, less);
            last = mid_first;
        }
        count = static_cast<int>(reinterpret_cast<unsigned char*>(last) -
                                 reinterpret_cast<unsigned char*>(first)) >>
                2;
    }

    if (count > 1) {
        InsertionSortPred<Rotate>(first, last, less);
    }
}

}  // namespace nfs::stl

// The argument preserves each original word-rotation kernel address.
NFS_BIND_CODE(0x0042df10, nfs::stl::InsertionSortPred<0x0040fd20u>);
NFS_DIAGNOSTIC_CODE(0x0042df10, nfs::stl::InsertionSortPred<0x0040fd20u>);
NFS_BIND_CODE(0x004f4940, nfs::stl::InsertionSortPred<0x004e4d90u>);
NFS_DIAGNOSTIC_CODE(0x004f4940, nfs::stl::InsertionSortPred<0x004e4d90u>);
NFS_BIND_CODE(0x0067e710, nfs::stl::InsertionSortPred<0x0066fa80u>);
NFS_DIAGNOSTIC_CODE(0x0067e710, nfs::stl::InsertionSortPred<0x0066fa80u>);
NFS_BIND_CODE(0x0070e0b0, nfs::stl::InsertionSortPred<0x00707200u>);
NFS_DIAGNOSTIC_CODE(0x0070e0b0, nfs::stl::InsertionSortPred<0x00707200u>);

// Each profile selects its existing three-word ordering, heap push and rotation
// instantiations. The controller calls the shared stages directly.
NFS_BIND_CODE(0x00432bf0,
            nfs::stl::SortPred<0x0041e7c0u, 0x0040fcc0u, 0x0040fd20u>);
NFS_DIAGNOSTIC_CODE(0x00432bf0,
            nfs::stl::SortPred<0x0041e7c0u, 0x0040fcc0u, 0x0040fd20u>);
NFS_BIND_CODE(0x004f7720,
            nfs::stl::SortPred<0x004eb4f0u, 0x004e4d30u, 0x004e4d90u>);
NFS_DIAGNOSTIC_CODE(0x004f7720,
            nfs::stl::SortPred<0x004eb4f0u, 0x004e4d30u, 0x004e4d90u>);
NFS_BIND_CODE(0x00681170,
            nfs::stl::SortPred<0x00676c80u, 0x0066fa20u, 0x0066fa80u>);
NFS_DIAGNOSTIC_CODE(0x00681170,
            nfs::stl::SortPred<0x00676c80u, 0x0066fa20u, 0x0066fa80u>);
NFS_BIND_CODE(0x0070fc90,
            nfs::stl::SortPred<0x00707070u, 0x007072c0u, 0x00707200u>);
NFS_DIAGNOSTIC_CODE(0x0070fc90,
            nfs::stl::SortPred<0x00707070u, 0x007072c0u, 0x00707200u>);
