#include "game/containers/key_heap_ordering.h"
#include "core/original.h"
#include <cstdint>

namespace nfs::containers {
namespace {
using Word = unsigned __attribute__((may_alias));
using AdjustWords = void(void*, int, int, unsigned);
using AdjustPairs = void(void*, int, int, unsigned, unsigned);
enum class PairOrder { LowFirst, HighFirst };

unsigned Read(std::uintptr_t address) {
    return *reinterpret_cast<const volatile Word*>(address);
}
void Write(std::uintptr_t address, unsigned value) {
    *reinterpret_cast<volatile Word*>(address) = value;
}
int Count(std::uintptr_t first, std::uintptr_t last, unsigned shift) {
    return static_cast<std::int32_t>(last - first) >> shift;
}
void* Pointer(std::uintptr_t address) {
    return reinterpret_cast<void*>(address);
}

__attribute__((noipa))
void MakeWords(std::uintptr_t first, std::uintptr_t last, AdjustWords* adjust) {
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    const int count = Count(first, last, 2);
    int hole = count / 2;
    while (hole > 0) {
        const unsigned value = Read(first + static_cast<unsigned>(hole - 1) * 4u);
        --hole;
        adjust(Pointer(first), hole, count, value);
    }
}

__attribute__((noipa))
void SortWords(std::uintptr_t first, std::uintptr_t last, AdjustWords* adjust) {
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    while (Count(first, last, 2) > 1) {
        const std::uintptr_t tail = last - 4u;
        const unsigned value = Read(tail);
        const unsigned root = Read(first);
        Write(tail, root);
        adjust(Pointer(first), 0, Count(first, tail, 2), value);
        last = tail;
    }
}

__attribute__((noipa))
void MakePairs(std::uintptr_t first, std::uintptr_t last, PairOrder order,
               AdjustPairs* adjust) {
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    const int count = Count(first, last, 3);
    int hole = count / 2;
    while (hole > 0) {
        const std::uintptr_t value = first + static_cast<unsigned>(hole - 1) * 8u;
        unsigned low, high;
        if (order == PairOrder::LowFirst) {
            low = Read(value);
            high = Read(value + 4u);
        } else {
            high = Read(value + 4u);
            low = Read(value);
        }
        --hole;
        adjust(Pointer(first), hole, count, low, high);
    }
}

__attribute__((noipa))
void SortPairs(std::uintptr_t first, std::uintptr_t last, PairOrder order,
               AdjustPairs* adjust) {
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    while (Count(first, last, 3) > 1) {
        const std::uintptr_t tail = last - 8u;
        unsigned low, high, root;
        if (order == PairOrder::LowFirst) {
            root = Read(first);
            low = Read(tail);
            high = Read(tail + 4u);
        } else {
            high = Read(tail + 4u);
            low = Read(tail);
            root = Read(first);
        }
        Write(tail, root);
        // The high root word is fetched after the low destination publication.
        const unsigned rootHigh = Read(first + 4u);
        Write(tail + 4u, rootHigh);
        adjust(Pointer(first), 0, Count(first, tail, 3), low, high);
        last = tail;
    }
}

void AdjustTypeHandlers(void* first, int hole, int count, unsigned low, unsigned high) {
    KeyHeapOrdering::RestoreTypeHandlers(first, hole, count, low, high);
}
void AdjustAudioEffects(void* first, int hole, int count, unsigned low, unsigned high) {
    KeyHeapOrdering::RestoreAudioEffects(first, hole, count, low, high);
}
void AdjustGameplayEntries(void* first, int hole, int count, unsigned low, unsigned high) {
    KeyHeapOrdering::RestoreGameplayEntries(first, hole, count, low, high);
}
void AdjustResolvers(void* first, int hole, int count, unsigned low, unsigned high) {
    KeyHeapOrdering::RestoreResolvers(first, hole, count, low, high);
}
void AdjustBuiltins(void* first, int hole, int count, unsigned low, unsigned high) {
    KeyHeapOrdering::RestoreBuiltins(first, hole, count, low, high);
}
void AdjustEffectDrawRecords(void* first, int hole, int count, unsigned low, unsigned high) {
    KeyHeapOrdering::RestoreEffectDrawRecords(first, hole, count, low, high);
}
void AdjustGameplayKeys(void* first, int hole, int count, unsigned low) {
    KeyHeapOrdering::RestoreGameplayKeys(first, hole, count, low);
}
void AdjustGameplayRecords(void* first, int hole, int count, unsigned low) {
    KeyHeapOrdering::RestoreGameplayRecords(first, hole, count, low);
}
void AdjustRequestWords(void* first, int hole, int count, unsigned low) {
    KeyHeapOrdering::RestoreRequestWords(first, hole, count, low);
}
void AdjustPursuitWords(void* first, int hole, int count, unsigned low) {
    KeyHeapOrdering::RestorePursuitWords(first, hole, count, low);
}
void AdjustRelocations(void* first, int hole, int count, unsigned low) {
    KeyHeapOrdering::RestoreRelocations(first, hole, count, low);
}
}  // namespace

void KeyHeapOrdering::MakeTypeHandlers(void* first, void* last) {
    MakePairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::LowFirst, &AdjustTypeHandlers);
}

void KeyHeapOrdering::SortTypeHandlers(void* first, void* last) {
    SortPairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::LowFirst, &AdjustTypeHandlers);
}

void KeyHeapOrdering::MakeAudioEffects(void* first, void* last) {
    MakePairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::HighFirst, &AdjustAudioEffects);
}

void KeyHeapOrdering::SortAudioEffects(void* first, void* last) {
    SortPairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::HighFirst, &AdjustAudioEffects);
}

void KeyHeapOrdering::MakeGameplayEntries(void* first, void* last) {
    MakePairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::HighFirst, &AdjustGameplayEntries);
}

void KeyHeapOrdering::SortGameplayEntries(void* first, void* last) {
    SortPairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::HighFirst, &AdjustGameplayEntries);
}

void KeyHeapOrdering::MakeResolvers(void* first, void* last) {
    MakePairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::LowFirst, &AdjustResolvers);
}

void KeyHeapOrdering::SortResolvers(void* first, void* last) {
    SortPairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::LowFirst, &AdjustResolvers);
}

void KeyHeapOrdering::MakeBuiltins(void* first, void* last) {
    MakePairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::LowFirst, &AdjustBuiltins);
}

void KeyHeapOrdering::SortBuiltins(void* first, void* last) {
    SortPairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::LowFirst, &AdjustBuiltins);
}

void KeyHeapOrdering::MakeEffectDrawRecords(void* first, void* last) {
    MakePairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::HighFirst, &AdjustEffectDrawRecords);
}

void KeyHeapOrdering::SortEffectDrawRecords(void* first, void* last) {
    SortPairs(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), PairOrder::HighFirst, &AdjustEffectDrawRecords);
}

void KeyHeapOrdering::MakeGameplayKeys(void* first, void* last) {
    MakeWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustGameplayKeys);
}

void KeyHeapOrdering::SortGameplayKeys(void* first, void* last) {
    SortWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustGameplayKeys);
}

void KeyHeapOrdering::MakeGameplayRecords(void* first, void* last) {
    MakeWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustGameplayRecords);
}

void KeyHeapOrdering::SortGameplayRecords(void* first, void* last) {
    SortWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustGameplayRecords);
}

void KeyHeapOrdering::MakeRequestWords(void* first, void* last) {
    MakeWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustRequestWords);
}

void KeyHeapOrdering::SortRequestWords(void* first, void* last) {
    SortWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustRequestWords);
}

void KeyHeapOrdering::MakePursuitWords(void* first, void* last) {
    MakeWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustPursuitWords);
}

void KeyHeapOrdering::SortPursuitWords(void* first, void* last) {
    SortWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustPursuitWords);
}

void KeyHeapOrdering::MakeRelocations(void* first, void* last) {
    MakeWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustRelocations);
}

void KeyHeapOrdering::SortRelocations(void* first, void* last) {
    SortWords(reinterpret_cast<std::uintptr_t>(first),
              reinterpret_cast<std::uintptr_t>(last), &AdjustRelocations);
}
}  // namespace nfs::containers
