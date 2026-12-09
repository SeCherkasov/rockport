#include "game/containers/key_heap_ordering.h"
#include <cstddef>
#include <cstdint>

namespace nfs::containers {
static_assert(offsetof(KeyHeapWordExtractionArguments, last) == 4);
static_assert(offsetof(KeyHeapWordExtractionArguments, result) == 8);
static_assert(offsetof(KeyHeapWordExtractionArguments, value) == 12);
static_assert(sizeof(KeyHeapWordExtractionArguments) == 16);
namespace {
using Word = unsigned __attribute__((may_alias));
using RestoreWord = unsigned (*)(void*, int, int, unsigned);
enum class EmptyReply { ByteSpan, LastPointer };
unsigned ReadWord(std::uintptr_t address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void WriteWord(std::uintptr_t address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
int WordCount(unsigned bytes) {
    return static_cast<std::int32_t>(bytes) >> 2;
}
__attribute__((noipa))
unsigned CopyRootAndRestore(const volatile KeyHeapWordExtractionArguments* arguments,
                            RestoreWord restore) {
    std::uintptr_t first = reinterpret_cast<std::uintptr_t>(arguments->first);
    const unsigned root = ReadWord(first);
    const std::uintptr_t result = reinterpret_cast<std::uintptr_t>(arguments->result);
    WriteWord(result, root);
    // The copy can alias either original incoming cell.
    const std::uintptr_t last = reinterpret_cast<std::uintptr_t>(arguments->last);
    const unsigned value = arguments->value;
    asm volatile("" : "+r"(first) : : "memory");
    return restore(reinterpret_cast<void*>(first), 0, WordCount(last - first), value);
}
__attribute__((noipa))
unsigned ExchangeRootAndRestore(std::uintptr_t first, std::uintptr_t last,
                                RestoreWord restore) {
    const std::uintptr_t tail = last - 4u;
    const unsigned value = ReadWord(tail);
    const unsigned root = ReadWord(first);
    WriteWord(tail, root);
    asm volatile("" : "+r"(first) : : "memory");
    return restore(reinterpret_cast<void*>(first), 0, WordCount(tail - first), value);
}
__attribute__((noipa))
unsigned PopWordIfMultiple(std::uintptr_t first, std::uintptr_t last,
                           RestoreWord restore, EmptyReply reply) {
    const unsigned bytes = last - first;
    if (static_cast<std::int32_t>(bytes & ~3u) <= 4) {
        return reply == EmptyReply::ByteSpan ? bytes : static_cast<unsigned>(last);
    }
    return ExchangeRootAndRestore(first, last, restore);
}
}  // namespace

unsigned KeyHeapOrdering::ExtractGameplayKeysToIncoming(const volatile KeyHeapWordExtractionArguments* arguments) {
    return CopyRootAndRestore(arguments, &RestoreGameplayKeys);
}
unsigned KeyHeapOrdering::ExtractGameplayKeysTo(void* first, void* last, void* result, unsigned value) {
    volatile KeyHeapWordExtractionArguments arguments{first, last, result, value};
    return ExtractGameplayKeysToIncoming(&arguments);
}

unsigned KeyHeapOrdering::ExtractGameplayRecordsToIncoming(const volatile KeyHeapWordExtractionArguments* arguments) {
    return CopyRootAndRestore(arguments, &RestoreGameplayRecords);
}
unsigned KeyHeapOrdering::ExtractGameplayRecordsTo(void* first, void* last, void* result, unsigned value) {
    volatile KeyHeapWordExtractionArguments arguments{first, last, result, value};
    return ExtractGameplayRecordsToIncoming(&arguments);
}

unsigned KeyHeapOrdering::ExtractRequestWordsToIncoming(const volatile KeyHeapWordExtractionArguments* arguments) {
    return CopyRootAndRestore(arguments, &RestoreRequestWords);
}
unsigned KeyHeapOrdering::ExtractRequestWordsTo(void* first, void* last, void* result, unsigned value) {
    volatile KeyHeapWordExtractionArguments arguments{first, last, result, value};
    return ExtractRequestWordsToIncoming(&arguments);
}

unsigned KeyHeapOrdering::ExtractPursuitWordsToIncoming(const volatile KeyHeapWordExtractionArguments* arguments) {
    return CopyRootAndRestore(arguments, &RestorePursuitWords);
}
unsigned KeyHeapOrdering::ExtractPursuitWordsTo(void* first, void* last, void* result, unsigned value) {
    volatile KeyHeapWordExtractionArguments arguments{first, last, result, value};
    return ExtractPursuitWordsToIncoming(&arguments);
}

unsigned KeyHeapOrdering::ExtractRelocationsToIncoming(const volatile KeyHeapWordExtractionArguments* arguments) {
    return CopyRootAndRestore(arguments, &RestoreRelocations);
}
unsigned KeyHeapOrdering::ExtractRelocationsTo(void* first, void* last, void* result, unsigned value) {
    volatile KeyHeapWordExtractionArguments arguments{first, last, result, value};
    return ExtractRelocationsToIncoming(&arguments);
}

unsigned KeyHeapOrdering::PopGameplayKeys(void* first, void* last) {
    return ExchangeRootAndRestore(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestoreGameplayKeys);
}

unsigned KeyHeapOrdering::PopGameplayRecords(void* first, void* last) {
    return ExchangeRootAndRestore(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestoreGameplayRecords);
}

unsigned KeyHeapOrdering::PopRequestWords(void* first, void* last) {
    return ExchangeRootAndRestore(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestoreRequestWords);
}

unsigned KeyHeapOrdering::PopPursuitWords(void* first, void* last) {
    return ExchangeRootAndRestore(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestorePursuitWords);
}

unsigned KeyHeapOrdering::PopRelocations(void* first, void* last) {
    return ExchangeRootAndRestore(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestoreRelocations);
}

unsigned KeyHeapOrdering::PopGameplayKeysIfMultiple(void* first, void* last) {
    return PopWordIfMultiple(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestoreGameplayKeys, EmptyReply::ByteSpan);
}

unsigned KeyHeapOrdering::PopGameplayRecordsIfMultiple(void* first, void* last) {
    return PopWordIfMultiple(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestoreGameplayRecords, EmptyReply::ByteSpan);
}

unsigned KeyHeapOrdering::PopRequestWordsIfMultiple(void* first, void* last) {
    return PopWordIfMultiple(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestoreRequestWords, EmptyReply::LastPointer);
}

unsigned KeyHeapOrdering::PopPursuitWordsIfMultiple(void* first, void* last) {
    return PopWordIfMultiple(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestorePursuitWords, EmptyReply::LastPointer);
}
unsigned KeyHeapOrdering::PopRelocationsIfMultiple(void* first, void* last) {
    return PopWordIfMultiple(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), &RestoreRelocations, EmptyReply::ByteSpan);
}

}  // namespace nfs::containers
