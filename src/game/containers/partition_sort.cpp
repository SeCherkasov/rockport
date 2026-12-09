#include "game/memory/heap/ref_counted_node_heap.h"
#include "game/containers/partition_sort.h"
#include "game/containers/key_heap_ordering.h"
#include "game/containers/key_insertion.h"
#include "game/containers/key_partition.h"

namespace nfs::containers {
struct PartitionSortPlan {
    unsigned shift;
    PartitionRun* (*partition)(PartitionRun*, unsigned char*, unsigned char*);
    void (*insertion)(unsigned char*, unsigned char*);
    void (*makeHeap)(unsigned char*, unsigned char*);
    void (*sortHeap)(unsigned char*, unsigned char*);
};
namespace {

// Existing provider boundaries retain each record family's ordering policy.
void InsertResolvers(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortResolvers(first, last);
}
void MakeResolversHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeResolvers(first, last);
}
void SortResolversHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortResolvers(first, last);
}
constexpr PartitionSortPlan kResolvers{3, &KeyPartition::Resolvers,
    &InsertResolvers, &MakeResolversHeap, &SortResolversHeap};
void InsertBuiltins(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortBuiltins(first, last);
}
void MakeBuiltinsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeBuiltins(first, last);
}
void SortBuiltinsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortBuiltins(first, last);
}
constexpr PartitionSortPlan kBuiltins{3, &KeyPartition::Builtins,
    &InsertBuiltins, &MakeBuiltinsHeap, &SortBuiltinsHeap};
void MakeSharedBlocksHeap(unsigned char* first, unsigned char* last) {
    memory::RefCountedNodeHeap::Build(first, last);
}
void SortSharedBlocksHeap(unsigned char* first, unsigned char* last) {
    memory::RefCountedNodeHeap::Sort(first, last);
}
constexpr PartitionSortPlan kSharedBlocks{2, &KeyPartition::SharedBlocks,
    &KeyPartition::InsertSharedBlocks, &MakeSharedBlocksHeap, &SortSharedBlocksHeap};
void InsertTypeHandlers(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortTypeHandlers(first, last);
}
void MakeTypeHandlersHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeTypeHandlers(first, last);
}
void SortTypeHandlersHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortTypeHandlers(first, last);
}
constexpr PartitionSortPlan kTypeHandlers{3, &KeyPartition::TypeHandlers,
    &InsertTypeHandlers, &MakeTypeHandlersHeap, &SortTypeHandlersHeap};
void InsertAudioEffects(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortAudioEffects(first, last);
}
void MakeAudioEffectsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeAudioEffects(first, last);
}
void SortAudioEffectsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortAudioEffects(first, last);
}
constexpr PartitionSortPlan kAudioEffects{3, &KeyPartition::AudioEffects,
    &InsertAudioEffects, &MakeAudioEffectsHeap, &SortAudioEffectsHeap};
void InsertGameplayEntries(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortGameplayEntries(first, last);
}
void MakeGameplayEntriesHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeGameplayEntries(first, last);
}
void SortGameplayEntriesHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortGameplayEntries(first, last);
}
constexpr PartitionSortPlan kGameplayEntries{3, &KeyPartition::GameplayEntries,
    &InsertGameplayEntries, &MakeGameplayEntriesHeap, &SortGameplayEntriesHeap};
void InsertGameplayKeys(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortGameplayKeys(first, last);
}
void MakeGameplayKeysHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeGameplayKeys(first, last);
}
void SortGameplayKeysHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortGameplayKeys(first, last);
}
constexpr PartitionSortPlan kGameplayKeys{2, &KeyPartition::GameplayKeys,
    &InsertGameplayKeys, &MakeGameplayKeysHeap, &SortGameplayKeysHeap};
void InsertGameplayRecords(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortGameplayRecords(first, last);
}
void MakeGameplayRecordsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeGameplayRecords(first, last);
}
void SortGameplayRecordsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortGameplayRecords(first, last);
}
constexpr PartitionSortPlan kGameplayRecords{2, &KeyPartition::GameplayRecords,
    &InsertGameplayRecords, &MakeGameplayRecordsHeap, &SortGameplayRecordsHeap};
void MakeEffectDrawRecordsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeEffectDrawRecords(first, last);
}
void SortEffectDrawRecordsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortEffectDrawRecords(first, last);
}
constexpr PartitionSortPlan kEffectDrawRecords{3, &KeyPartition::EffectDrawRecords,
    &KeyPartition::InsertEffectDrawRecords, &MakeEffectDrawRecordsHeap, &SortEffectDrawRecordsHeap};
void InsertRequestWords(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortRequestWords(first, last);
}
void MakeRequestWordsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeRequestWords(first, last);
}
void SortRequestWordsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortRequestWords(first, last);
}
constexpr PartitionSortPlan kRequestWords{2, &KeyPartition::RequestWords,
    &InsertRequestWords, &MakeRequestWordsHeap, &SortRequestWordsHeap};
void InsertPursuitWords(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortPursuitWords(first, last);
}
void MakePursuitWordsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakePursuitWords(first, last);
}
void SortPursuitWordsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortPursuitWords(first, last);
}
constexpr PartitionSortPlan kPursuitWords{2, &KeyPartition::PursuitWords,
    &InsertPursuitWords, &MakePursuitWordsHeap, &SortPursuitWordsHeap};
void InsertRelocations(unsigned char* first, unsigned char* last) {
    KeyInsertion::SortRelocations(first, last);
}
void MakeRelocationsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::MakeRelocations(first, last);
}
void SortRelocationsHeap(unsigned char* first, unsigned char* last) {
    KeyHeapOrdering::SortRelocations(first, last);
}
constexpr PartitionSortPlan kRelocations{2, &KeyPartition::Relocations,
    &InsertRelocations, &MakeRelocationsHeap, &SortRelocationsHeap};
unsigned char* Bytes(std::uintptr_t address) {
    return reinterpret_cast<unsigned char*>(address);
}
int Count(std::uintptr_t first, std::uintptr_t last, unsigned shift) {
    return static_cast<int>(last - first) >> shift;
}
int Distance(std::uintptr_t first, std::uintptr_t last, unsigned shift) {
    return static_cast<int>((last - first) & ~((1u << shift) - 1u));
}
void FinishSmallRange(std::uintptr_t first, std::uintptr_t last, int count,
                      const PartitionSortPlan& plan) {
    if (count > 1) {
        plan.insertion(Bytes(first), Bytes(last));
    }
}
}  // namespace

__attribute__((noipa))
void PartitionSort::SortIncoming(volatile PartitionSortArguments* incoming,
                                 const PartitionSortPlan& plan) {
    std::uintptr_t first = incoming->first;
    std::uintptr_t last = incoming->last;
    asm volatile("" : "+r"(first), "+r"(last) : : "memory");
    const int count = Count(first, last, plan.shift);
    if (count <= 32) {
        FinishSmallRange(first, last, count, plan);
        return;
    }
    SortRange(first, last, incoming->ideal, plan);
}

void PartitionSort::SortRange(std::uintptr_t first, std::uintptr_t last,
                              int ideal, const PartitionSortPlan& plan) {
    int count = Count(first, last, plan.shift);
    while (count > 32) {
        if (ideal <= 0) {
            if (Distance(first, last, plan.shift) > static_cast<int>(1u << plan.shift)) {
                plan.makeHeap(Bytes(first), Bytes(last));
            }
            plan.sortHeap(Bytes(first), Bytes(last));
            return;
        }
        PartitionRun split;
        plan.partition(&split, Bytes(first), Bytes(last));
        const std::uintptr_t rightFirst = split.last;
        const int half = ideal / 2;
        ideal = half + half / 2;
        const std::uintptr_t leftLast = split.first;
        if (Distance(first, leftLast, plan.shift) <
            Distance(rightFirst, last, plan.shift)) {
            SortRange(first, leftLast, ideal, plan);
            first = rightFirst;
        } else {
            SortRange(rightFirst, last, ideal, plan);
            last = split.first;
        }
        count = Count(first, last, plan.shift);
    }
    FinishSmallRange(first, last, count, plan);
}

void PartitionSort::ResolversIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kResolvers);
}
void PartitionSort::SortResolvers(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kResolvers);
}

void PartitionSort::BuiltinsIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kBuiltins);
}
void PartitionSort::SortBuiltins(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kBuiltins);
}

void PartitionSort::SharedBlocksIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kSharedBlocks);
}
void PartitionSort::SortSharedBlocks(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kSharedBlocks);
}
void PartitionSort::TypeHandlersIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kTypeHandlers);
}
void PartitionSort::SortTypeHandlers(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kTypeHandlers);
}

void PartitionSort::AudioEffectsIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kAudioEffects);
}
void PartitionSort::SortAudioEffects(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kAudioEffects);
}

void PartitionSort::GameplayEntriesIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kGameplayEntries);
}
void PartitionSort::SortGameplayEntries(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kGameplayEntries);
}

void PartitionSort::GameplayKeysIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kGameplayKeys);
}
void PartitionSort::SortGameplayKeys(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kGameplayKeys);
}

void PartitionSort::GameplayRecordsIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kGameplayRecords);
}
void PartitionSort::SortGameplayRecords(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kGameplayRecords);
}

void PartitionSort::EffectDrawRecordsIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kEffectDrawRecords);
}
void PartitionSort::SortEffectDrawRecords(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kEffectDrawRecords);
}

void PartitionSort::RequestWordsIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kRequestWords);
}
void PartitionSort::SortRequestWords(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kRequestWords);
}

void PartitionSort::PursuitWordsIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kPursuitWords);
}
void PartitionSort::SortPursuitWords(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kPursuitWords);
}

void PartitionSort::RelocationsIncoming(volatile PartitionSortArguments* incoming) {
    SortIncoming(incoming, kRelocations);
}
void PartitionSort::SortRelocations(void* first, void* last, int ideal) {
    PartitionSortArguments incoming{reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), ideal};
    SortIncoming(&incoming, kRelocations);
}

void PartitionSort::SortAllPursuitWords(void* first, void* last) {
    SortPursuitWords(first, last, Count(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), 2));
}

void PartitionSort::SortAllRelocations(void* first, void* last) {
    SortRelocations(first, last, Count(reinterpret_cast<std::uintptr_t>(first),
        reinterpret_cast<std::uintptr_t>(last), 2));
}
}  // namespace nfs::containers
