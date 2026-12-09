#include "game/containers/predicate_word_ordering.h"
#include "core/hook.h"
#include "core/original.h"

// The heap half of <algorithm>, six shapes of it. MSVC 7.1 instantiated each
// one per translation unit and the linker folded none of them; what separates
// the copies of a shape is one address -- the _Adjust_heap the shape hands
// each turn to -- and, in two of the six, the element size instead.
//
// That neighbour is reached by its address rather than by name, and several of
// those addresses are already ours. Deliberate, and the same reasoning as in
// stl/sortshapes.cpp next door: the call wants whatever stands at the address,
// the original while the address is still the game's and our replacement once
// it is not. `OriginalAt` would mean the opposite.
//
// The index arithmetic is signed throughout and the original spells the halving
// out as cdq / sub / sar rather than as a shift, so a count of one gives a hole
// of zero and not of minus one. Plain integer division says the same thing.

namespace nfs::stl {

// The comparator the two explicit shapes carry, and the same one
// stl/sortshapes.cpp names: two words by value, the answer in al, the caller
// cleans the stack.
using HeapLessFn = WordOrderPredicate;

// The two element types the shapes below carry. They are at namespace scope
// rather than in the anonymous namespace below, and that is not a matter of
// taste: they stand in the signatures of FillTriples, CopyBackward12 and the
// two eight-byte heap shapes, and a type with no linkage there gives those
// replacements internal linkage. They are still compiled and still installed,
// but `make abi` looks its symbols up by name and would find none -- six
// addresses would leave the check reporting "no such symbol in the module"
// instead of comparing anything. stl/vectorinsert8.cpp spells out the same
// reason for its own element.

// Eight bytes an element, keyed on the first word. The answer is the
// neighbour's own and is not read here.
struct HeapPair {
    unsigned key;    // +0x00
    unsigned value;  // +0x04
};

// Twelve bytes an element, and nothing in the two range shapes below looks
// inside one.
struct Triple {
    unsigned first;   // +0x00
    unsigned second;  // +0x04
    unsigned third;   // +0x08
};

// 0x0040FCC0 and two copies: the sift-up half of the heap. The value climbs
// while its parent compares less than it, and it stops at the hole the caller
// started from rather than at the root. stl/sortshapes.cpp reaches all three
// of these addresses from AdjustHeap, which is the sift-down half.
void PushHeapValue(unsigned* first, int hole, int top, unsigned value,
                   HeapLessFn* less) {
    int parent = (hole - 1) / 2;
    while (top < hole && less(first[parent], value) != 0) {
        first[hole] = first[parent];
        hole = parent;
        parent = (hole - 1) / 2;
    }
    first[hole] = value;
}

// 0x00426060 and three copies: make_heap with the comparator passed along.
template <unsigned PushHeap>
void MakeHeapPred(unsigned* first, unsigned* last, HeapLessFn* less) {
    const int count = static_cast<int>(last - first);
    int hole = count / 2;
    while (hole > 0) {
        const unsigned value = first[hole - 1];
        --hole;
        AdjustHeap<PushHeap>(first, hole, count, value, less);
    }
}

// 0x00430650 and three copies: sort_heap with the comparator passed along.
template <unsigned PushHeap>
void SortHeapPred(unsigned* first, unsigned* last, HeapLessFn* less) {
    int count = static_cast<int>(last - first);
    while (count > 1) {
        const unsigned value = last[-1];
        last[-1] = first[0];
        AdjustHeap<PushHeap>(first, 0, count - 1, value, less);
        --last;
        --count;
    }
}

// 0x0040F130 and two copies, byte for byte the same three times over:
// copy_backward of twelve-byte elements. The answer is the beginning of what
// was written, which is what the caller needs and what the original leaves in
// eax on both paths.
Triple* CopyBackward12(Triple* first, Triple* last, Triple* dest_end) {
    if (first == last) {
        return dest_end;
    }
    do {
        --last;
        --dest_end;
        dest_end->first = last->first;
        dest_end->second = last->second;
        dest_end->third = last->third;
    } while (last != first);
    return dest_end;
}

// 0x0040E940 and two copies, byte for byte the same three times over: one
// twelve-byte value written over a range. The value is re-read from its own
// address on every turn, not held in registers.
Triple* FillTriples(Triple* first, Triple* last, const Triple* value) {
    while (first != last) {
        first->first = value->first;
        first->second = value->second;
        first->third = value->third;
        ++first;
    }
    return last;
}

// 0x006EBEF0 and three copies, byte for byte the same four times over: the
// compacting half of remove_if over eight-byte elements, and the half
// stl/sortshapes.cpp hands the rest of the work to. What the predicate accepts
// is what is dropped; the answer is the new end of the destination.
unsigned char* CompactPairs(unsigned char* first, unsigned char* last,
                            unsigned char* out,
                            unsigned char (*accepts)(void*)) {
    if (first == last) {
        return out;
    }
    do {
        if (accepts(first) == 0) {
            unsigned* const to = reinterpret_cast<unsigned*>(out);
            const unsigned* const from =
                reinterpret_cast<const unsigned*>(first);
            to[0] = from[0];
            to[1] = from[1];
            out += 8;
        }
        first += 8;
    } while (first != last);
    return out;
}

// 0x005E08C0 and two copies: two pointers compared. The original zeroes eax
// before `sete`, so the answer is a whole word of zero or one and not just a
// byte of it; an `unsigned` return says that and `bool` would not.
unsigned NFS_STDCALL PointersEqual(const void* lhs, const void* rhs) {
    return lhs == rhs ? 1u : 0u;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0040fcc0, nfs::stl::PushHeapValue);
NFS_DIAGNOSTIC_CODE(0x0040fcc0, nfs::stl::PushHeapValue);
NFS_BIND_CODE(0x004e4d30, nfs::stl::PushHeapValue);
NFS_DIAGNOSTIC_CODE(0x004e4d30, nfs::stl::PushHeapValue);
NFS_BIND_CODE(0x0066fa20, nfs::stl::PushHeapValue);
NFS_DIAGNOSTIC_CODE(0x0066fa20, nfs::stl::PushHeapValue);



NFS_BIND_CODE(0x00426060, nfs::stl::MakeHeapPred<0x0040fcc0u>);
NFS_DIAGNOSTIC_CODE(0x00426060, nfs::stl::MakeHeapPred<0x0040fcc0u>);
NFS_BIND_CODE(0x004f2630, nfs::stl::MakeHeapPred<0x004e4d30u>);
NFS_DIAGNOSTIC_CODE(0x004f2630, nfs::stl::MakeHeapPred<0x004e4d30u>);
NFS_BIND_CODE(0x0067b2c0, nfs::stl::MakeHeapPred<0x0066fa20u>);
NFS_DIAGNOSTIC_CODE(0x0067b2c0, nfs::stl::MakeHeapPred<0x0066fa20u>);
NFS_BIND_CODE(0x0070c0b0, nfs::stl::MakeHeapPred<0x007072c0u>);
NFS_DIAGNOSTIC_CODE(0x0070c0b0, nfs::stl::MakeHeapPred<0x007072c0u>);

NFS_BIND_CODE(0x00430650, nfs::stl::SortHeapPred<0x0040fcc0u>);
NFS_DIAGNOSTIC_CODE(0x00430650, nfs::stl::SortHeapPred<0x0040fcc0u>);
NFS_BIND_CODE(0x004f50e0, nfs::stl::SortHeapPred<0x004e4d30u>);
NFS_DIAGNOSTIC_CODE(0x004f50e0, nfs::stl::SortHeapPred<0x004e4d30u>);
NFS_BIND_CODE(0x00680660, nfs::stl::SortHeapPred<0x0066fa20u>);
NFS_DIAGNOSTIC_CODE(0x00680660, nfs::stl::SortHeapPred<0x0066fa20u>);
NFS_BIND_CODE(0x0070f020, nfs::stl::SortHeapPred<0x007072c0u>);
NFS_DIAGNOSTIC_CODE(0x0070f020, nfs::stl::SortHeapPred<0x007072c0u>);



NFS_BIND_CODE(0x0040f130, nfs::stl::CopyBackward12);
NFS_DIAGNOSTIC_CODE(0x0040f130, nfs::stl::CopyBackward12);
NFS_BIND_CODE(0x0040f200, nfs::stl::CopyBackward12);
NFS_DIAGNOSTIC_CODE(0x0040f200, nfs::stl::CopyBackward12);
NFS_BIND_CODE(0x006ceb40, nfs::stl::CopyBackward12);
NFS_DIAGNOSTIC_CODE(0x006ceb40, nfs::stl::CopyBackward12);

NFS_BIND_CODE(0x0040e940, nfs::stl::FillTriples);
NFS_DIAGNOSTIC_CODE(0x0040e940, nfs::stl::FillTriples);
NFS_BIND_CODE(0x0040e9a0, nfs::stl::FillTriples);
NFS_DIAGNOSTIC_CODE(0x0040e9a0, nfs::stl::FillTriples);
NFS_BIND_CODE(0x006cea30, nfs::stl::FillTriples);
NFS_DIAGNOSTIC_CODE(0x006cea30, nfs::stl::FillTriples);

NFS_BIND_CODE(0x006ebef0, nfs::stl::CompactPairs);
NFS_DIAGNOSTIC_CODE(0x006ebef0, nfs::stl::CompactPairs);
NFS_BIND_CODE(0x006ebf70, nfs::stl::CompactPairs);
NFS_DIAGNOSTIC_CODE(0x006ebf70, nfs::stl::CompactPairs);
NFS_BIND_CODE(0x006ebff0, nfs::stl::CompactPairs);
NFS_DIAGNOSTIC_CODE(0x006ebff0, nfs::stl::CompactPairs);
NFS_BIND_CODE(0x006ec070, nfs::stl::CompactPairs);
NFS_DIAGNOSTIC_CODE(0x006ec070, nfs::stl::CompactPairs);

NFS_BIND_CODE(0x005e08c0, nfs::stl::PointersEqual);
NFS_DIAGNOSTIC_CODE(0x005e08c0, nfs::stl::PointersEqual);
NFS_BIND_CODE(0x00655d90, nfs::stl::PointersEqual);
NFS_DIAGNOSTIC_CODE(0x00655d90, nfs::stl::PointersEqual);
NFS_BIND_CODE(0x006560b0, nfs::stl::PointersEqual);
NFS_DIAGNOSTIC_CODE(0x006560b0, nfs::stl::PointersEqual);
