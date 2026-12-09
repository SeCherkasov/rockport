#pragma once

namespace nfs::stl {

// Cdecl comparison of two four-byte values; only AL is the reply.
using WordOrderPredicate = unsigned char(unsigned, unsigned);

// The equal-to-pivot run is published through an explicit two-word output.
// Direct controllers consume this output; the retained void mutation API
// does not model the partition entry's native raw EAX reply.
struct PredicatePartitionRun {
    unsigned char* first;
    unsigned char* second;
};

// Stage IDs select the existing three-word ordering, heap-push and rotation
// instantiations. Every relation within this word-sort cycle is a direct call.
void Sort3(unsigned* first, unsigned* second, unsigned* third,
           WordOrderPredicate* less);

template <unsigned Med3>
void MedianPred(unsigned* first, unsigned* mid, unsigned* last,
                WordOrderPredicate* less);

void PushHeapValue(unsigned* first, int hole, int top, unsigned value,
                   WordOrderPredicate* less);
// This native profile has distinct physical argument reloads. Keep its
// existing mutation body separate from the three held-value profiles.
void PushHeap_7072c0(void** first, int hole, int top, void* value,
                      WordOrderPredicate* less);

template <unsigned PushHeap>
void AdjustHeap(unsigned* first, int hole, int length, unsigned value,
                WordOrderPredicate* less);

template <unsigned Med3>
void UnguardedPartitionPred(PredicatePartitionRun* result, unsigned* first,
                            unsigned* last, WordOrderPredicate* less);

template <unsigned PushHeap>
void MakeHeapPred(unsigned* first, unsigned* last, WordOrderPredicate* less);

template <unsigned PushHeap>
void SortHeapPred(unsigned* first, unsigned* last, WordOrderPredicate* less);

template <unsigned Rotate>
void InsertionSortPred(unsigned* first, unsigned* last, WordOrderPredicate* less);

template <unsigned Med3, unsigned PushHeap, unsigned Rotate>
void SortPred(unsigned* first, unsigned* last, int ideal, WordOrderPredicate* less);

}  // namespace nfs::stl
