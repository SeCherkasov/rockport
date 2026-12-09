#include "game/containers/key_heap_ordering.h"
#include <cstddef>
#include <cstdint>

namespace nfs::stl {
struct Pair;
Pair* Median3Pairs(Pair* first, Pair* middle, Pair* last);
}

namespace nfs::containers {
static_assert(sizeof(KeyHeapPivotArguments) == 12);
static_assert(offsetof(KeyHeapPivotArguments, middle) == 4);
static_assert(offsetof(KeyHeapPivotArguments, last) == 8);
namespace {
using Address = std::uintptr_t;
void* At(Address address) { return reinterpret_cast<void*>(address); }
void* Median(Address first, Address middle, Address last) {
    return stl::Median3Pairs(reinterpret_cast<stl::Pair*>(first),
                             reinterpret_cast<stl::Pair*>(middle),
                             reinterpret_cast<stl::Pair*>(last));
}
}  // namespace

void* KeyHeapOrdering::SelectPairPivotIncoming(volatile KeyHeapPivotArguments* arguments) {
    const Address first = reinterpret_cast<Address>(arguments->first);
    const Address initialLast = reinterpret_cast<Address>(arguments->last);
    const int count = static_cast<std::int32_t>(initialLast - first) >> 3;
    if (count <= 0x28) {
        const Address middle = reinterpret_cast<Address>(arguments->middle);
        return Median(first, middle, initialLast);
    }
    const unsigned step = static_cast<unsigned>((count + 1) / 8) * 8u;
    const Address firstSample = first + step;
    // Native writes the original incoming first cell before any median call.
    arguments->first = At(firstSample);
    Median(first, firstSample, first + step * 2u);
    const Address middle = reinterpret_cast<Address>(arguments->middle);
    Median(middle - step, middle, middle + step);
    const Address last = reinterpret_cast<Address>(arguments->last);
    const Address lastSample = initialLast - step;
    Median(last - step * 2u, lastSample, last);
    const Address selectedFirst = reinterpret_cast<Address>(arguments->first);
    return Median(selectedFirst, middle, lastSample);
}

void* KeyHeapOrdering::SelectPairPivot(void* first, void* middle, void* last) {
    volatile KeyHeapPivotArguments outgoing{first, middle, last};
    return SelectPairPivotIncoming(&outgoing);
}
}  // namespace nfs::containers
