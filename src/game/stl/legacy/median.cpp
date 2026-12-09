#include "game/containers/predicate_word_ordering.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::stl {
void* OrderThreePairs(void* first, void* second, void* third);
}  // namespace nfs::stl



// 0x005EB0D0 and three more: 0x005EB230, 0x007092D0 and 0x00709560. The first
// pair differ in nothing but the targets of their own branches, which are
// relative by construction. The second pair are the same function again with
// a different register allocation -- the shape does not match, so the form
// sweep put them in a group of their own, but read side by side they are the
// same twelve steps in the same order over the same offsets.
//
// It is the pivot chooser of the sort at 0x005ED170: three pointers in, and on
// the way out the middle one holds the median. Up to forty-one elements that
// is the median of the three given; beyond that it is the median of nine --
// three triples spread a step apart, each sorted, and then their three middles
// sorted in turn.
//
// The elements are four bytes and the comparison is `jae`, so they are
// unsigned. `last` is dereferenced, so the caller hands in the last element
// and not the position past it.

namespace nfs::stl {

namespace {

// The whole function is this one step, sixteen times over: leave the smaller
// of the two behind. The original reads both before writing either.
void Order(unsigned* lower, unsigned* upper) {
    const unsigned high = *upper;
    const unsigned low = *lower;
    if (high < low) {
        *upper = low;
        *lower = high;
    }
}

}  // namespace

void MedianOfNine(unsigned* first, unsigned* mid, unsigned* last) {
    const int count = static_cast<int>(last - first);
    if (count <= 0x28) {
        Order(first, mid);
        Order(mid, last);
        Order(first, mid);
        return;
    }

    // A signed division by eight, rounded toward zero, exactly as the original
    // spells it out with `cdq; and edx,7; add eax,edx; sar eax,3`.
    const int step = (count + 1) / 8;

    Order(first, first + step);
    Order(first + step, first + 2 * step);
    Order(first, first + step);

    Order(mid - step, mid);
    Order(mid, mid + step);
    Order(mid - step, mid);

    Order(last - 2 * step, last - step);
    Order(last - step, last);
    Order(last - 2 * step, last - step);

    Order(first + step, mid);
    Order(mid, last - step);
    Order(first + step, mid);
}

// 0x0072D2B0: the same chooser once more, folded the same way, and it differs
// from the four above in one thing only -- every one of its sixteen guards is
// `jge` where theirs is `jae`. The elements are four bytes either way; these
// are signed. Nothing else in the body moves: the same threshold of forty-one,
// the same `cdq; and edx,7; add eax,edx; sar eax,3` step, the same twelve
// orderings in the same order, and `last` dereferenced, so the caller hands in
// the last element and not the position past it.
//
// One caller, the sort at 0x0072E570, and it does not read eax.
namespace {

void OrderSigned(int* lower, int* upper) {
    const int high = *upper;
    const int low = *lower;
    if (high < low) {
        *upper = low;
        *lower = high;
    }
}

}  // namespace

void MedianOfNineSigned(int* first, int* mid, int* last) {
    const int count = static_cast<int>(last - first);
    if (count <= 0x28) {
        OrderSigned(first, mid);
        OrderSigned(mid, last);
        OrderSigned(first, mid);
        return;
    }

    const int step = (count + 1) / 8;

    OrderSigned(first, first + step);
    OrderSigned(first + step, first + 2 * step);
    OrderSigned(first, first + step);

    OrderSigned(mid - step, mid);
    OrderSigned(mid, mid + step);
    OrderSigned(mid - step, mid);

    OrderSigned(last - 2 * step, last - step);
    OrderSigned(last - step, last);
    OrderSigned(last - 2 * step, last - step);

    OrderSigned(first + step, mid);
    OrderSigned(mid, last - step);
    OrderSigned(first + step, mid);
}

// 0x00425FB0 and three more: 0x004F2580, 0x0067B210 and 0x00709410. The same
// chooser with the comparison passed in, and this time _Med3 is not folded
// into it -- it stays four calls, which is what makes the shape above and this
// one look so different for the same source. The fourth copy is the odd one
// again: 163 bytes to the others' 167, one spill fewer and the arguments held
// in different registers, and read against the first it is the same steps in
// the same order.
//
// The threshold is the same forty-one elements, and so is the step: a signed
// division of the count plus one by eight.
//
// Each of the four native profiles uses the shared typed three-word stage.
template <unsigned Med3>
void MedianPred(unsigned* first, unsigned* mid, unsigned* last,
                WordOrderPredicate* less) {
    static_assert(Med3 == 0x0041e7c0u || Med3 == 0x004eb4f0u ||
                  Med3 == 0x00676c80u || Med3 == 0x00707070u);
    const int count = static_cast<int>(last - first);
    if (count <= 0x28) {
        Sort3(first, mid, last, less);
        return;
    }

    const int step = (count + 1) / 8;

    Sort3(first, first + step, first + 2 * step, less);
    Sort3(mid - step, mid, mid + step, less);
    Sort3(last - 2 * step, last - step, last, less);
    Sort3(first + step, mid, last - step, less);
}

// 0x00456880, 0x005EAFC0 and 0x006DDAD0: the same chooser once more, over
// eight-byte elements this time, and with _Med3 left as four calls rather than
// folded in. It is the Ninther of memory/fastmemleaves.cpp to the instruction;
// what separates the three copies is only which _Med3 each was linked to, and
// the three of those are three copies of one function as well.
//
// One of the three, 0x005E7D00, is ours already -- stl/rangeops.cpp restored
// it as Median3Pairs. It goes by name; the other two by address. The pointer
// is typed on void so that both spellings fit one parameter, which is the same
// reason msvc/deletepool.cpp types its destructors that way.
struct Pair;
Pair* Median3Pairs(Pair* first, Pair* middle, Pair* last);

namespace {

using Med3Fn = void*(void*, void*, void*);

inline void* NintherPairsBody(unsigned char* first, unsigned char* mid,
                              unsigned char* last, Med3Fn* med3) {
    const int count = static_cast<int>((last - first) / 8);
    if (count <= 0x28) {
        return med3(first, mid, last);
    }

    const int step = (count + 1) / 8 * 8;

    med3(first, first + step, first + 2 * step);
    med3(mid - step, mid, mid + step);
    med3(last - 2 * step, last - step, last);
    return med3(first + step, mid, last - step);
}

}  // namespace

// A function pointer written as a literal address must reach the inlined
// helper through `Opaque`. At -O2 and above GCC constant-propagates the
// address into the helper and then tries to resolve it to a symbol; there is
// none at a game address, so it declares the call unreachable and emits the
// whole function as a single `ud2`. Nothing warns, and in the game it is
// SIGILL on the first call. See docs/WORKFLOW.md.
// 0x00456880
void* NintherPairs_456880(void* first, void* mid, void* last) {
    return NintherPairsBody(static_cast<unsigned char*>(first),
                            static_cast<unsigned char*>(mid),
                            static_cast<unsigned char*>(last),
                            ::nfs::Opaque(::nfs::Named<Med3Fn>(&::nfs::stl::OrderThreePairs)));
}
// Through the address rather than by name: the original makes a plain
// `call` here, and the call has to land on whatever stands at that
// address -- our body today, a neighbouring plugin's patch tomorrow.
using Median3PairsFn = decltype(::nfs::stl::Median3Pairs);

// 0x005EAFC0
void* NintherPairs_5eafc0(void* first, void* mid, void* last) {
    return NintherPairsBody(static_cast<unsigned char*>(first),
                            static_cast<unsigned char*>(mid),
                            static_cast<unsigned char*>(last),
                            ::nfs::Opaque(reinterpret_cast<Med3Fn*>(
                                ::nfs::Named<Median3PairsFn>(&::nfs::stl::Median3Pairs))));
}
// 0x006DDAD0
void* NintherPairs_6ddad0(void* first, void* mid, void* last) {
    return NintherPairsBody(static_cast<unsigned char*>(first),
                            static_cast<unsigned char*>(mid),
                            static_cast<unsigned char*>(last),
                            ::nfs::Opaque(::nfs::CodeAt<Med3Fn>(0x006da160u)));
}


}  // namespace nfs::stl

NFS_BIND_CODE(0x005eb0d0, nfs::stl::MedianOfNine);
NFS_DIAGNOSTIC_CODE(0x005eb0d0, nfs::stl::MedianOfNine);
NFS_BIND_CODE(0x005eb230, nfs::stl::MedianOfNine);
NFS_DIAGNOSTIC_CODE(0x005eb230, nfs::stl::MedianOfNine);
NFS_BIND_CODE(0x007092d0, nfs::stl::MedianOfNine);
NFS_DIAGNOSTIC_CODE(0x007092d0, nfs::stl::MedianOfNine);
NFS_BIND_CODE(0x00709560, nfs::stl::MedianOfNine);
NFS_DIAGNOSTIC_CODE(0x00709560, nfs::stl::MedianOfNine);

NFS_BIND_CODE(0x0072d2b0, nfs::stl::MedianOfNineSigned);
NFS_DIAGNOSTIC_CODE(0x0072d2b0, nfs::stl::MedianOfNineSigned);

// The argument is the _Med3 each copy calls.
NFS_BIND_CODE(0x00425fb0, nfs::stl::MedianPred<0x0041e7c0u>);
NFS_DIAGNOSTIC_CODE(0x00425fb0, nfs::stl::MedianPred<0x0041e7c0u>);
NFS_BIND_CODE(0x004f2580, nfs::stl::MedianPred<0x004eb4f0u>);
NFS_DIAGNOSTIC_CODE(0x004f2580, nfs::stl::MedianPred<0x004eb4f0u>);
NFS_BIND_CODE(0x0067b210, nfs::stl::MedianPred<0x00676c80u>);
NFS_DIAGNOSTIC_CODE(0x0067b210, nfs::stl::MedianPred<0x00676c80u>);
NFS_BIND_CODE(0x00709410, nfs::stl::MedianPred<0x00707070u>);
NFS_DIAGNOSTIC_CODE(0x00709410, nfs::stl::MedianPred<0x00707070u>);

NFS_BIND_CODE(0x00456880, nfs::stl::NintherPairs_456880);
NFS_DIAGNOSTIC_CODE(0x00456880, nfs::stl::NintherPairs_456880);
NFS_BIND_CODE(0x005eafc0, nfs::stl::NintherPairs_5eafc0);
NFS_DIAGNOSTIC_CODE(0x005eafc0, nfs::stl::NintherPairs_5eafc0);
NFS_BIND_CODE(0x006ddad0, nfs::stl::NintherPairs_6ddad0);
NFS_DIAGNOSTIC_CODE(0x006ddad0, nfs::stl::NintherPairs_6ddad0);
