#include "game/containers/key_heap_ordering.h"
#include <cstddef>
#include <cstdint>

namespace nfs::containers {
static_assert(offsetof(KeyHeapExtractionArguments, result) == 8);
static_assert(offsetof(KeyHeapExtractionArguments, low) == 12);
static_assert(offsetof(KeyHeapExtractionArguments, high) == 16);
static_assert(sizeof(KeyHeapExtractionArguments) == 20);
namespace {
using Word = unsigned __attribute__((may_alias));
using Restore = unsigned (*)(void*, int, int, unsigned, unsigned);
enum class SavedPairOrder { TailFirst, RootFirst, SplitTail };
unsigned Read(std::uintptr_t address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void Write(std::uintptr_t address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
int PairCount(unsigned bytes) {
    return static_cast<std::int32_t>(bytes) >> 3;
}
__attribute__((noipa))
unsigned ExtractTo(const volatile KeyHeapExtractionArguments* arguments,
                   Restore restore, bool lowFirst) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const unsigned rootLow = Read(first);
    const std::uintptr_t result = reinterpret_cast<std::uintptr_t>(arguments->result);
    Write(result, rootLow);
    const unsigned rootHigh = Read(first + 4u);
    Write(result + 4u, rootHigh);
    unsigned low;
    unsigned high;
    if (lowFirst) {
        low = arguments->low;
        high = arguments->high;
    } else {
        high = arguments->high;
        low = arguments->low;
    }
    const std::uintptr_t last = reinterpret_cast<std::uintptr_t>(arguments->last);
    asm volatile("" : "+r"(first) : : "memory");
    return restore(reinterpret_cast<void*>(first), 0, PairCount(last - first), low, high);
}
__attribute__((noipa))
unsigned ExchangeAndRestore(std::uintptr_t first, std::uintptr_t last,
                            unsigned rootLow, bool rootLoaded,
                            SavedPairOrder order, Restore restore) {
    const std::uintptr_t tail = last - 8u;
    unsigned low;
    unsigned high;
    if (order == SavedPairOrder::RootFirst) {
        if (!rootLoaded) {
            rootLow = Read(first);
        }
        low = Read(tail);
        high = Read(tail + 4u);
    } else if (order == SavedPairOrder::SplitTail) {
        low = Read(tail);
        rootLow = Read(first);
        high = Read(tail + 4u);
    } else {
        low = Read(tail);
        high = Read(tail + 4u);
        rootLow = Read(first);
    }
    Write(tail, rootLow);
    const unsigned rootHigh = Read(first + 4u);
    Write(tail + 4u, rootHigh);
    asm volatile("" : "+r"(first) : : "memory");
    return restore(reinterpret_cast<void*>(first), 0, PairCount(tail - first), low, high);
}
__attribute__((noipa))
unsigned PopRange(std::uintptr_t first, std::uintptr_t last,
                  Restore restore, bool rootBeforeTail) {
    if (rootBeforeTail) {
        const unsigned rootLow = Read(first);
        return ExchangeAndRestore(first, last, rootLow, true,
                                  SavedPairOrder::RootFirst, restore);
    }
    return ExchangeAndRestore(first, last, 0, false,
                              SavedPairOrder::TailFirst, restore);
}
__attribute__((noipa))
unsigned PopIfMultiple(std::uintptr_t first, std::uintptr_t last,
                       Restore restore, SavedPairOrder order) {
    const unsigned bytes = last - first;
    if (static_cast<std::int32_t>(bytes & ~7u) <= 8) {
        // Native leaves the original last pointer in EAX on this exit.
        return static_cast<unsigned>(last);
    }
    return ExchangeAndRestore(first, last, 0, false, order, restore);
}
}  // namespace

unsigned KeyHeapOrdering::ExtractTypeHandlersToIncoming(const volatile KeyHeapExtractionArguments* arguments) {
    return ExtractTo(arguments, &RestoreTypeHandlers, true);
}
unsigned KeyHeapOrdering::ExtractTypeHandlersTo(void* first, void* last, void* result, unsigned low, unsigned high) {
    volatile KeyHeapExtractionArguments arguments{first, last, result, low, high};
    return ExtractTypeHandlersToIncoming(&arguments);
}

unsigned KeyHeapOrdering::PopTypeHandlersIfMultiple(void* first, void* last) {
    return PopIfMultiple(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreTypeHandlers, SavedPairOrder::RootFirst);
}

unsigned KeyHeapOrdering::ExtractAudioEffectsToIncoming(const volatile KeyHeapExtractionArguments* arguments) {
    return ExtractTo(arguments, &RestoreAudioEffects, false);
}
unsigned KeyHeapOrdering::ExtractAudioEffectsTo(void* first, void* last, void* result, unsigned low, unsigned high) {
    volatile KeyHeapExtractionArguments arguments{first, last, result, low, high};
    return ExtractAudioEffectsToIncoming(&arguments);
}

unsigned KeyHeapOrdering::PopAudioEffects(void* first, void* last) {
    return PopRange(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreAudioEffects, false);
}

unsigned KeyHeapOrdering::PopAudioEffectsIfMultiple(void* first, void* last) {
    return PopIfMultiple(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreAudioEffects, SavedPairOrder::TailFirst);
}

unsigned KeyHeapOrdering::ExtractGameplayEntriesToIncoming(const volatile KeyHeapExtractionArguments* arguments) {
    return ExtractTo(arguments, &RestoreGameplayEntries, false);
}
unsigned KeyHeapOrdering::ExtractGameplayEntriesTo(void* first, void* last, void* result, unsigned low, unsigned high) {
    volatile KeyHeapExtractionArguments arguments{first, last, result, low, high};
    return ExtractGameplayEntriesToIncoming(&arguments);
}

unsigned KeyHeapOrdering::PopGameplayEntriesIfMultiple(void* first, void* last) {
    return PopIfMultiple(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreGameplayEntries, SavedPairOrder::SplitTail);
}

unsigned KeyHeapOrdering::PopResolvers(void* first, void* last) {
    return PopRange(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreResolvers, true);
}

unsigned KeyHeapOrdering::PopResolversIfMultiple(void* first, void* last) {
    return PopIfMultiple(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreResolvers, SavedPairOrder::TailFirst);
}

unsigned KeyHeapOrdering::PopBuiltins(void* first, void* last) {
    return PopRange(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreBuiltins, true);
}

unsigned KeyHeapOrdering::PopBuiltinsIfMultiple(void* first, void* last) {
    return PopIfMultiple(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreBuiltins, SavedPairOrder::TailFirst);
}

unsigned KeyHeapOrdering::ExtractEffectDrawRecordsToIncoming(const volatile KeyHeapExtractionArguments* arguments) {
    return ExtractTo(arguments, &RestoreEffectDrawRecords, false);
}
unsigned KeyHeapOrdering::ExtractEffectDrawRecordsTo(void* first, void* last, void* result, unsigned low, unsigned high) {
    volatile KeyHeapExtractionArguments arguments{first, last, result, low, high};
    return ExtractEffectDrawRecordsToIncoming(&arguments);
}

unsigned KeyHeapOrdering::PopEffectDrawRecords(void* first, void* last) {
    return PopRange(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreEffectDrawRecords, false);
}

unsigned KeyHeapOrdering::PopEffectDrawRecordsIfMultiple(void* first, void* last) {
    return PopIfMultiple(reinterpret_cast<std::uintptr_t>(first), reinterpret_cast<std::uintptr_t>(last), &RestoreEffectDrawRecords, SavedPairOrder::SplitTail);
}
unsigned KeyHeapOrdering::PopTypeHandlers(void* first, void* last) {
    return PopRange(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestoreTypeHandlers, true);
}

unsigned KeyHeapOrdering::ExtractResolversToIncoming(const volatile KeyHeapExtractionArguments* arguments) {
    return ExtractTo(arguments, &RestoreResolvers, true);
}
unsigned KeyHeapOrdering::ExtractResolversTo(void* first, void* last, void* result, unsigned low, unsigned high) {
    volatile KeyHeapExtractionArguments arguments{first, last, result, low, high};
    return ExtractResolversToIncoming(&arguments);
}
unsigned KeyHeapOrdering::ExtractBuiltinsToIncoming(const volatile KeyHeapExtractionArguments* arguments) {
    return ExtractTo(arguments, &RestoreBuiltins, true);
}
unsigned KeyHeapOrdering::ExtractBuiltinsTo(void* first, void* last, void* result, unsigned low, unsigned high) {
    volatile KeyHeapExtractionArguments arguments{first, last, result, low, high};
    return ExtractBuiltinsToIncoming(&arguments);
}

}  // namespace nfs::containers
