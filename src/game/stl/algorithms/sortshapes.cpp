#include "game/containers/predicate_word_ordering.h"
#include "core/hook.h"
#include "core/original.h"

// Four shapes of the sequence algorithms, each of them written out by MSVC 7.1
// once per instantiation and never folded by the linker. What separates the
// copies of a shape is a number and nothing else: the element size, or the
// address of the neighbour the shape hands the rest of the work to.
//
// That neighbour is reached by its address rather than by name, and some of
// those addresses are already ours. That is deliberate and not the mistake
// `make abi` looks for: the call wants whatever stands at the address -- the
// original while the address is still the game's, our replacement once it is
// not -- and both do the same thing. `OriginalAt` would mean the opposite.

namespace nfs::stl {
namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

}  // namespace

// The comparator every one of these carries: two words by value, the answer in
// al, and the caller cleans the stack.
using LessFn = WordOrderPredicate;

// 0x0041E7C0 and three copies. Three words put in order by the comparator, in
// the three comparisons that suffice.
void Sort3(unsigned* first, unsigned* second, unsigned* third, LessFn* less) {
    if (less(*second, *first) != 0) {
        const unsigned held = *second;
        *second = *first;
        *first = held;
    }
    if (less(*third, *second) != 0) {
        const unsigned held = *third;
        *third = *second;
        *second = held;
    }
    if (less(*second, *first) != 0) {
        const unsigned held = *second;
        *second = *first;
        *first = held;
    }
}

// 0x0041E820 and three copies: the sift-down half of the heap, ending in a
// call to the sift-up half. The hole walks to the greater child, and the value
// itself is never written here -- that is the neighbour's work.
template <unsigned PushHeap>
void AdjustHeap(unsigned* first, int hole, int length, unsigned value,
                LessFn* less) {
    const int top = hole;
    int child = 2 * hole + 2;
    while (child < length) {
        if (less(first[child], first[child - 1]) != 0) {
            --child;
        }
        first[hole] = first[child];
        hole = child;
        child = 2 * child + 2;
    }
    if (child == length) {
        first[hole] = first[length - 1];
        hole = length - 1;
    }
    if constexpr (PushHeap == 0x007072c0u) {
        PushHeap_7072c0(reinterpret_cast<void**>(first), hole, top,
                         reinterpret_cast<void*>(value), less);
    } else {
        static_assert(PushHeap == 0x0040fcc0u || PushHeap == 0x004e4d30u ||
                      PushHeap == 0x0066fa20u);
        PushHeapValue(first, hole, top, value, less);
    }
}

// 0x00675F60 and four copies: the first element the predicate accepts, and
// then the compacting half. The stride is the element size; nothing here
// dereferences an element, so the type never appears.
template <unsigned Stride, unsigned Compact>
unsigned char* RemoveIf(unsigned char* first, unsigned char* last,
                        unsigned char (*accepts)(void*)) {
    if (first == last) {
        return first;
    }
    while (accepts(first) == 0) {
        first += Stride;
        if (first == last) {
            return first;
        }
    }
    if (first == last) {
        return first;
    }
    using CompactFn = unsigned char*(unsigned char*, unsigned char*,
                                     unsigned char*, unsigned char (*)(void*));
    return CodeAddress<CompactFn*>(Compact)(first + Stride, last, first,
                                                 accepts);
}

// The answer of both range copies is the destination end, and it is not an
// accident of code generation: fourteen call sites read eax straight after
// the call. `make retval` is what said so -- both were void until then, and
// both worked only while GCC happened to leave the right word behind.
//
// 0x0041E220 and seven copies: a half-open range copied element by element,
// each element `Words` words wide. The destination is tested on every turn,
// not once before the loop -- the original tests it inside, and a null
// destination skips the copy but still advances.
template <unsigned Words>
unsigned char* CopyElements(unsigned char* first, unsigned char* last,
                            unsigned char* out) {
    if (first == last) {
        return out;
    }
    do {
        if (out != nullptr) {
            unsigned* const to = reinterpret_cast<unsigned*>(out);
            const unsigned* const from =
                reinterpret_cast<const unsigned*>(first);
            for (unsigned index = 0; index < Words; ++index) {
                to[index] = from[index];
            }
        }
        first += Words * 4u;
        out += Words * 4u;
    } while (first != last);
    return out;
}


// 0x0040F590 and five copies, byte for byte the same function six times over:
// the same range copy as CopyElements, but the element is twelve bytes and the
// original writes its three words out rather than running `rep movsd`. The
// destination is tested on every turn here too.
unsigned char* CopyTriples(unsigned char* first, unsigned char* last,
                           unsigned char* out) {
    if (first == last) {
        return out;
    }
    do {
        if (out != nullptr) {
            unsigned* const to = reinterpret_cast<unsigned*>(out);
            const unsigned* const from =
                reinterpret_cast<const unsigned*>(first);
            to[0] = from[0];
            to[1] = from[1];
            to[2] = from[2];
        }
        first += 12;
        out += 12;
    } while (first != last);
    return out;
}

}  // namespace nfs::stl

NFS_BIND_CODE(0x0041e7c0, nfs::stl::Sort3);
NFS_DIAGNOSTIC_CODE(0x0041e7c0, nfs::stl::Sort3);
NFS_BIND_CODE(0x004eb4f0, nfs::stl::Sort3);
NFS_DIAGNOSTIC_CODE(0x004eb4f0, nfs::stl::Sort3);
NFS_BIND_CODE(0x00676c80, nfs::stl::Sort3);
NFS_DIAGNOSTIC_CODE(0x00676c80, nfs::stl::Sort3);
NFS_BIND_CODE(0x00707070, nfs::stl::Sort3);
NFS_DIAGNOSTIC_CODE(0x00707070, nfs::stl::Sort3);

NFS_BIND_CODE(0x0041e820, nfs::stl::AdjustHeap<0x0040fcc0u>);
NFS_DIAGNOSTIC_CODE(0x0041e820, nfs::stl::AdjustHeap<0x0040fcc0u>);
NFS_BIND_CODE(0x004eb550, nfs::stl::AdjustHeap<0x004e4d30u>);
NFS_DIAGNOSTIC_CODE(0x004eb550, nfs::stl::AdjustHeap<0x004e4d30u>);
NFS_BIND_CODE(0x00676ce0, nfs::stl::AdjustHeap<0x0066fa20u>);
NFS_DIAGNOSTIC_CODE(0x00676ce0, nfs::stl::AdjustHeap<0x0066fa20u>);
NFS_BIND_CODE(0x00709740, nfs::stl::AdjustHeap<0x007072c0u>);
NFS_DIAGNOSTIC_CODE(0x00709740, nfs::stl::AdjustHeap<0x007072c0u>);

NFS_BIND_CODE(0x00675f60, nfs::stl::RemoveIf<0x18u, 0x0066f2b0u>);
NFS_DIAGNOSTIC_CODE(0x00675f60, nfs::stl::RemoveIf<0x18u, 0x0066f2b0u>);
NFS_BIND_CODE(0x006f0270, nfs::stl::RemoveIf<0x8u, 0x006ebef0u>);
NFS_DIAGNOSTIC_CODE(0x006f0270, nfs::stl::RemoveIf<0x8u, 0x006ebef0u>);
NFS_BIND_CODE(0x006f02c0, nfs::stl::RemoveIf<0x8u, 0x006ebf70u>);
NFS_DIAGNOSTIC_CODE(0x006f02c0, nfs::stl::RemoveIf<0x8u, 0x006ebf70u>);
NFS_BIND_CODE(0x006f0310, nfs::stl::RemoveIf<0x8u, 0x006ebff0u>);
NFS_DIAGNOSTIC_CODE(0x006f0310, nfs::stl::RemoveIf<0x8u, 0x006ebff0u>);
NFS_BIND_CODE(0x006f0360, nfs::stl::RemoveIf<0x8u, 0x006ec070u>);
NFS_DIAGNOSTIC_CODE(0x006f0360, nfs::stl::RemoveIf<0x8u, 0x006ec070u>);

NFS_BIND_CODE(0x0041e220, nfs::stl::CopyElements<8u>);
NFS_DIAGNOSTIC_CODE(0x0041e220, nfs::stl::CopyElements<8u>);
NFS_BIND_CODE(0x0041e380, nfs::stl::CopyElements<8u>);
NFS_DIAGNOSTIC_CODE(0x0041e380, nfs::stl::CopyElements<8u>);
NFS_BIND_CODE(0x00703b10, nfs::stl::CopyElements<0xbu>);
NFS_DIAGNOSTIC_CODE(0x00703b10, nfs::stl::CopyElements<0xbu>);
NFS_BIND_CODE(0x00706d10, nfs::stl::CopyElements<0xbu>);
NFS_DIAGNOSTIC_CODE(0x00706d10, nfs::stl::CopyElements<0xbu>);
NFS_BIND_CODE(0x0076c160, nfs::stl::CopyElements<0xau>);
NFS_DIAGNOSTIC_CODE(0x0076c160, nfs::stl::CopyElements<0xau>);
NFS_BIND_CODE(0x0076c190, nfs::stl::CopyElements<0xcu>);
NFS_DIAGNOSTIC_CODE(0x0076c190, nfs::stl::CopyElements<0xcu>);
NFS_BIND_CODE(0x00772790, nfs::stl::CopyElements<0xau>);
NFS_DIAGNOSTIC_CODE(0x00772790, nfs::stl::CopyElements<0xau>);
NFS_BIND_CODE(0x007727c0, nfs::stl::CopyElements<0xcu>);
NFS_DIAGNOSTIC_CODE(0x007727c0, nfs::stl::CopyElements<0xcu>);

NFS_BIND_CODE(0x0040f590, nfs::stl::CopyTriples);
NFS_DIAGNOSTIC_CODE(0x0040f590, nfs::stl::CopyTriples);
NFS_BIND_CODE(0x0040f630, nfs::stl::CopyTriples);
NFS_DIAGNOSTIC_CODE(0x0040f630, nfs::stl::CopyTriples);
NFS_BIND_CODE(0x0041e2b0, nfs::stl::CopyTriples);
NFS_DIAGNOSTIC_CODE(0x0041e2b0, nfs::stl::CopyTriples);
NFS_BIND_CODE(0x00425ee0, nfs::stl::CopyTriples);
NFS_DIAGNOSTIC_CODE(0x00425ee0, nfs::stl::CopyTriples);
NFS_BIND_CODE(0x006da000, nfs::stl::CopyTriples);
NFS_DIAGNOSTIC_CODE(0x006da000, nfs::stl::CopyTriples);
NFS_BIND_CODE(0x006da040, nfs::stl::CopyTriples);
NFS_DIAGNOSTIC_CODE(0x006da040, nfs::stl::CopyTriples);
