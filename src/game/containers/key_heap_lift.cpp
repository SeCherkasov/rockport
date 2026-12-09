#include "game/containers/key_heap_ordering.h"
#include <cstddef>
#include <cstdint>

namespace nfs::containers {
static_assert(offsetof(KeyHeapLiftWordsArguments, value) == 12);
static_assert(sizeof(KeyHeapLiftWordsArguments) == 16);
static_assert(offsetof(KeyHeapLiftPairsArguments, low) == 12);
static_assert(offsetof(KeyHeapLiftPairsArguments, high) == 16);
static_assert(sizeof(KeyHeapLiftPairsArguments) == 20);
namespace {
using Word = unsigned __attribute__((may_alias));
unsigned Read(std::uintptr_t address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void Write(std::uintptr_t address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
int Parent(int hole) {
    return static_cast<std::int32_t>(static_cast<unsigned>(hole) - 1u) / 2;
}
std::uintptr_t Element(std::uintptr_t first, int index, unsigned width) {
    return first + static_cast<unsigned>(index) * width;
}
__attribute__((noipa))
unsigned LiftKeyPairs(const volatile KeyHeapLiftPairsArguments* arguments) {
    int hole = arguments->hole;
    const unsigned key = arguments->low;
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const int top = arguments->top;
    asm volatile("" : "+r"(first) : : "memory");
    int parent = Parent(hole);
    while (top < hole) {
        const unsigned parentKey = Read(Element(first, parent, 8));
        if (parentKey >= key) {
            break;
        }
        Write(Element(first, hole, 8), parentKey);
        // The source high word is read after the destination low publication.
        const unsigned parentHigh = Read(Element(first, parent, 8) + 4u);
        Write(Element(first, hole, 8) + 4u, parentHigh);
        hole = parent;
        parent = Parent(parent);
    }
    const unsigned high = arguments->high;
    Write(Element(first, hole, 8), key);
    Write(Element(first, hole, 8) + 4u, high);
    return high;
}
__attribute__((noipa))
unsigned LiftWholePairs(const volatile KeyHeapLiftPairsArguments* arguments) {
    int hole = arguments->hole;
    const int top = arguments->top;
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    asm volatile("" : "+r"(first) : : "memory");
    int parent = Parent(hole);
    while (top < hole) {
        const unsigned parentHigh = Read(Element(first, parent, 8) + 4u);
        const unsigned valueHigh = arguments->high;
        // Native reads the low source even when the high comparison stops.
        const unsigned parentLow = Read(Element(first, parent, 8));
        if (parentHigh > valueHigh) {
            break;
        }
        if (parentHigh == valueHigh) {
            const unsigned valueLow = arguments->low;
            if (parentLow >= valueLow) {
                break;
            }
        }
        Write(Element(first, hole, 8) + 4u, parentHigh);
        Write(Element(first, hole, 8), parentLow);
        hole = parent;
        parent = Parent(parent);
    }
    const unsigned low = arguments->low;
    const unsigned high = arguments->high;
    Write(Element(first, hole, 8), low);
    Write(Element(first, hole, 8) + 4u, high);
    return low;
}
__attribute__((noipa))
unsigned LiftWords(const volatile KeyHeapLiftWordsArguments* arguments,
                   bool signedKeys) {
    int hole = arguments->hole;
    int parent = Parent(hole);
    const int top = arguments->top;
    if (top >= hole) {
        // This exit loads the value before the base and returns that value.
        const unsigned value = arguments->value;
        const std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
        Write(Element(first, hole, 4), value);
        return value;
    }
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const unsigned value = arguments->value;
    asm volatile("" : "+r"(first) : : "memory");
    do {
        const unsigned parentValue = Read(Element(first, parent, 4));
        const bool stopped = signedKeys
            ? static_cast<std::int32_t>(parentValue) >= static_cast<std::int32_t>(value)
            : parentValue >= value;
        if (stopped) {
            break;
        }
        Write(Element(first, hole, 4), parentValue);
        hole = parent;
        parent = Parent(parent);
    } while (top < hole);
    Write(Element(first, hole, 4), value);
    return static_cast<unsigned>(parent);
}
}  // namespace

unsigned KeyHeapOrdering::LiftTypeHandlersIncoming(const volatile KeyHeapLiftPairsArguments* arguments) {
    return LiftKeyPairs(arguments);
}
unsigned KeyHeapOrdering::LiftTypeHandlers(void* first, int hole, int top, unsigned low, unsigned high) {
    volatile KeyHeapLiftPairsArguments arguments{first, hole, top, low, high};
    return LiftTypeHandlersIncoming(&arguments);
}

unsigned KeyHeapOrdering::LiftAudioEffectsIncoming(const volatile KeyHeapLiftPairsArguments* arguments) {
    return LiftKeyPairs(arguments);
}
unsigned KeyHeapOrdering::LiftAudioEffects(void* first, int hole, int top, unsigned low, unsigned high) {
    volatile KeyHeapLiftPairsArguments arguments{first, hole, top, low, high};
    return LiftAudioEffectsIncoming(&arguments);
}

unsigned KeyHeapOrdering::LiftGameplayEntriesIncoming(const volatile KeyHeapLiftPairsArguments* arguments) {
    return LiftKeyPairs(arguments);
}
unsigned KeyHeapOrdering::LiftGameplayEntries(void* first, int hole, int top, unsigned low, unsigned high) {
    volatile KeyHeapLiftPairsArguments arguments{first, hole, top, low, high};
    return LiftGameplayEntriesIncoming(&arguments);
}

unsigned KeyHeapOrdering::LiftResolversIncoming(const volatile KeyHeapLiftPairsArguments* arguments) {
    return LiftKeyPairs(arguments);
}
unsigned KeyHeapOrdering::LiftResolvers(void* first, int hole, int top, unsigned low, unsigned high) {
    volatile KeyHeapLiftPairsArguments arguments{first, hole, top, low, high};
    return LiftResolversIncoming(&arguments);
}

unsigned KeyHeapOrdering::LiftBuiltinsIncoming(const volatile KeyHeapLiftPairsArguments* arguments) {
    return LiftKeyPairs(arguments);
}
unsigned KeyHeapOrdering::LiftBuiltins(void* first, int hole, int top, unsigned low, unsigned high) {
    volatile KeyHeapLiftPairsArguments arguments{first, hole, top, low, high};
    return LiftBuiltinsIncoming(&arguments);
}

unsigned KeyHeapOrdering::LiftEffectDrawRecordsIncoming(const volatile KeyHeapLiftPairsArguments* arguments) {
    return LiftWholePairs(arguments);
}
unsigned KeyHeapOrdering::LiftEffectDrawRecords(void* first, int hole, int top, unsigned low, unsigned high) {
    volatile KeyHeapLiftPairsArguments arguments{first, hole, top, low, high};
    return LiftEffectDrawRecordsIncoming(&arguments);
}

unsigned KeyHeapOrdering::LiftGameplayKeysIncoming(const volatile KeyHeapLiftWordsArguments* arguments) {
    return LiftWords(arguments, false);
}
unsigned KeyHeapOrdering::LiftGameplayKeys(void* first, int hole, int top, unsigned low) {
    volatile KeyHeapLiftWordsArguments arguments{first, hole, top, low};
    return LiftGameplayKeysIncoming(&arguments);
}

unsigned KeyHeapOrdering::LiftGameplayRecordsIncoming(const volatile KeyHeapLiftWordsArguments* arguments) {
    return LiftWords(arguments, false);
}
unsigned KeyHeapOrdering::LiftGameplayRecords(void* first, int hole, int top, unsigned low) {
    volatile KeyHeapLiftWordsArguments arguments{first, hole, top, low};
    return LiftGameplayRecordsIncoming(&arguments);
}

unsigned KeyHeapOrdering::LiftRelocationsIncoming(const volatile KeyHeapLiftWordsArguments* arguments) {
    return LiftWords(arguments, true);
}
unsigned KeyHeapOrdering::LiftRelocations(void* first, int hole, int top, unsigned low) {
    volatile KeyHeapLiftWordsArguments arguments{first, hole, top, low};
    return LiftRelocationsIncoming(&arguments);
}
}  // namespace nfs::containers
