#include "game/containers/key_heap_ordering.h"
#include <cstddef>
#include <cstdint>

namespace nfs::containers {
static_assert(offsetof(KeyHeapWordsArguments, value) == 12);
static_assert(sizeof(KeyHeapWordsArguments) == 16);
static_assert(offsetof(KeyHeapPairsArguments, low) == 12);
static_assert(offsetof(KeyHeapPairsArguments, high) == 16);
static_assert(sizeof(KeyHeapPairsArguments) == 20);
namespace {
using Word = unsigned __attribute__((may_alias));
enum class KeyOrder { Unsigned, Signed, UnsignedPair };
unsigned Read(std::uintptr_t p) {
    return *reinterpret_cast<const volatile Word*>(p);
}
void Write(std::uintptr_t p, unsigned value) {
    *reinterpret_cast<volatile Word*>(p) = value;
}
int NextChild(int hole) {
    return static_cast<std::int32_t>(static_cast<unsigned>(hole) * 2u + 2u);
}
int Previous(int index) {
    return static_cast<std::int32_t>(static_cast<unsigned>(index) - 1u);
}
std::uintptr_t Element(std::uintptr_t first, int index, unsigned width) {
    return first + static_cast<unsigned>(index) * width;
}
bool ChildBelowLeft(std::uintptr_t right, unsigned width, KeyOrder order) {
    if (order == KeyOrder::UnsignedPair) {
        const unsigned rightHigh = Read(right + 4u);
        const unsigned leftHigh = Read(right - 4u);
        if (rightHigh != leftHigh) {
            return rightHigh < leftHigh;
        }
    }
    const unsigned rightKey = Read(right);
    const unsigned leftKey = Read(right - width);
    if (order == KeyOrder::Signed) {
        return static_cast<std::int32_t>(rightKey) < static_cast<std::int32_t>(leftKey);
    }
    return rightKey < leftKey;
}
void MoveChild(std::uintptr_t first, int hole, int child, unsigned width) {
    const std::uintptr_t from = Element(first, child, width);
    const std::uintptr_t to = Element(first, hole, width);
    const unsigned low = Read(from);
    Write(to, low);
    if (width == 8) {
        // This read follows the low destination write, even for aliased ranges.
        const unsigned high = Read(from + 4u);
        Write(to + 4u, high);
    }
}
__attribute__((noipa))
int SinkHole(std::uintptr_t first, int hole, int count, unsigned width,
             KeyOrder order) {
    int child = NextChild(hole);
    while (child < count) {
        if (ChildBelowLeft(Element(first, child, width), width, order)) {
            child = Previous(child);
        }
        MoveChild(first, hole, child, width);
        hole = child;
        child = NextChild(child);
    }
    if (child == count) {
        const int lastChild = Previous(count);
        MoveChild(first, hole, lastChild, width);
        hole = lastChild;
    }
    return hole;
}
unsigned LiftWord(std::uintptr_t first, int hole, int top, unsigned value) {
    int parent = Previous(hole) / 2;
    while (top < hole) {
        const unsigned parentValue = Read(Element(first, parent, 4));
        if (parentValue >= value) {
            break;
        }
        Write(Element(first, hole, 4), parentValue);
        hole = parent;
        parent = Previous(hole) / 2;
    }
    Write(Element(first, hole, 4), value);
    // Both inline native upward phases leave the final parent index in EAX.
    return static_cast<unsigned>(parent);
}
}  // namespace

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreTypeHandlersIncoming(const volatile KeyHeapPairsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 8, KeyOrder::Unsigned);
    const unsigned low = arguments->low;
    const unsigned high = arguments->high;
    return KeyHeapOrdering::LiftTypeHandlers(reinterpret_cast<void*>(first), hole, top, low, high);
}
unsigned KeyHeapOrdering::RestoreTypeHandlers(void* first, int hole, int count, unsigned low, unsigned high) {
    volatile KeyHeapPairsArguments arguments{first, hole, count, low, high};
    return RestoreTypeHandlersIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreAudioEffectsIncoming(const volatile KeyHeapPairsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 8, KeyOrder::Unsigned);
    const unsigned high = arguments->high;
    const unsigned low = arguments->low;
    return KeyHeapOrdering::LiftAudioEffects(reinterpret_cast<void*>(first), hole, top, low, high);
}
unsigned KeyHeapOrdering::RestoreAudioEffects(void* first, int hole, int count, unsigned low, unsigned high) {
    volatile KeyHeapPairsArguments arguments{first, hole, count, low, high};
    return RestoreAudioEffectsIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreGameplayEntriesIncoming(const volatile KeyHeapPairsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 8, KeyOrder::Unsigned);
    const unsigned high = arguments->high;
    const unsigned low = arguments->low;
    return KeyHeapOrdering::LiftGameplayEntries(reinterpret_cast<void*>(first), hole, top, low, high);
}
unsigned KeyHeapOrdering::RestoreGameplayEntries(void* first, int hole, int count, unsigned low, unsigned high) {
    volatile KeyHeapPairsArguments arguments{first, hole, count, low, high};
    return RestoreGameplayEntriesIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreResolversIncoming(const volatile KeyHeapPairsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 8, KeyOrder::Unsigned);
    const unsigned low = arguments->low;
    const unsigned high = arguments->high;
    return KeyHeapOrdering::LiftResolvers(reinterpret_cast<void*>(first), hole, top, low, high);
}
unsigned KeyHeapOrdering::RestoreResolvers(void* first, int hole, int count, unsigned low, unsigned high) {
    volatile KeyHeapPairsArguments arguments{first, hole, count, low, high};
    return RestoreResolversIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreBuiltinsIncoming(const volatile KeyHeapPairsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 8, KeyOrder::Unsigned);
    const unsigned low = arguments->low;
    const unsigned high = arguments->high;
    return KeyHeapOrdering::LiftBuiltins(reinterpret_cast<void*>(first), hole, top, low, high);
}
unsigned KeyHeapOrdering::RestoreBuiltins(void* first, int hole, int count, unsigned low, unsigned high) {
    volatile KeyHeapPairsArguments arguments{first, hole, count, low, high};
    return RestoreBuiltinsIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreEffectDrawRecordsIncoming(const volatile KeyHeapPairsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 8, KeyOrder::UnsignedPair);
    const unsigned high = arguments->high;
    const unsigned low = arguments->low;
    return KeyHeapOrdering::LiftEffectDrawRecords(reinterpret_cast<void*>(first), hole, top, low, high);
}
unsigned KeyHeapOrdering::RestoreEffectDrawRecords(void* first, int hole, int count, unsigned low, unsigned high) {
    volatile KeyHeapPairsArguments arguments{first, hole, count, low, high};
    return RestoreEffectDrawRecordsIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreGameplayKeysIncoming(const volatile KeyHeapWordsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 4, KeyOrder::Unsigned);
    const unsigned low = arguments->value;
    return KeyHeapOrdering::LiftGameplayKeys(reinterpret_cast<void*>(first), hole, top, low);
}
unsigned KeyHeapOrdering::RestoreGameplayKeys(void* first, int hole, int count, unsigned low) {
    volatile KeyHeapWordsArguments arguments{first, hole, count, low};
    return RestoreGameplayKeysIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreGameplayRecordsIncoming(const volatile KeyHeapWordsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 4, KeyOrder::Unsigned);
    const unsigned low = arguments->value;
    return KeyHeapOrdering::LiftGameplayRecords(reinterpret_cast<void*>(first), hole, top, low);
}
unsigned KeyHeapOrdering::RestoreGameplayRecords(void* first, int hole, int count, unsigned low) {
    volatile KeyHeapWordsArguments arguments{first, hole, count, low};
    return RestoreGameplayRecordsIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreRequestWordsIncoming(const volatile KeyHeapWordsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 4, KeyOrder::Unsigned);
    const unsigned low = arguments->value;
    return LiftWord(first, hole, top, low);
}
unsigned KeyHeapOrdering::RestoreRequestWords(void* first, int hole, int count, unsigned low) {
    volatile KeyHeapWordsArguments arguments{first, hole, count, low};
    return RestoreRequestWordsIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestorePursuitWordsIncoming(const volatile KeyHeapWordsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 4, KeyOrder::Unsigned);
    const unsigned low = arguments->value;
    return LiftWord(first, hole, top, low);
}
unsigned KeyHeapOrdering::RestorePursuitWords(void* first, int hole, int count, unsigned low) {
    volatile KeyHeapWordsArguments arguments{first, hole, count, low};
    return RestorePursuitWordsIncoming(&arguments);
}

__attribute__((noipa))
unsigned KeyHeapOrdering::RestoreRelocationsIncoming(const volatile KeyHeapWordsArguments* arguments) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->hole;
    const int count = arguments->count;
    asm volatile("" : "+r"(first) : : "memory");
    const int hole = SinkHole(first, top, count, 4, KeyOrder::Signed);
    const unsigned low = arguments->value;
    return KeyHeapOrdering::LiftRelocations(reinterpret_cast<void*>(first), hole, top, low);
}
unsigned KeyHeapOrdering::RestoreRelocations(void* first, int hole, int count, unsigned low) {
    volatile KeyHeapWordsArguments arguments{first, hole, count, low};
    return RestoreRelocationsIncoming(&arguments);
}
}  // namespace nfs::containers
