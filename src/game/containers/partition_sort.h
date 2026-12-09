#pragma once
#include <cstdint>
#include <cstddef>

namespace nfs::containers {
struct __attribute__((may_alias)) PartitionSortArguments {
    std::uintptr_t volatile first;
    std::uintptr_t volatile last;
    int volatile ideal;
};
static_assert(sizeof(PartitionSortArguments) == 12);
static_assert(offsetof(PartitionSortArguments, ideal) == 8);
struct PartitionSortPlan;
struct PartitionSortEntries;

// The ordering providers define the comparison and record movement; this
// controller owns partition scheduling, recursion budget and heap fallback.
class PartitionSort {
public:
    static void SortResolvers(void* first, void* last, int ideal);
    static void SortBuiltins(void* first, void* last, int ideal);
    static void SortSharedBlocks(void* first, void* last, int ideal);
    static void SortTypeHandlers(void* first, void* last, int ideal);
    static void SortAudioEffects(void* first, void* last, int ideal);
    static void SortGameplayEntries(void* first, void* last, int ideal);
    static void SortGameplayKeys(void* first, void* last, int ideal);
    static void SortGameplayRecords(void* first, void* last, int ideal);
    static void SortEffectDrawRecords(void* first, void* last, int ideal);
    static void SortRequestWords(void* first, void* last, int ideal);
    static void SortPursuitWords(void* first, void* last, int ideal);
    static void SortRelocations(void* first, void* last, int ideal);
    static void SortAllPursuitWords(void* first, void* last);
    static void SortAllRelocations(void* first, void* last);
private:
    friend struct PartitionSortEntries;
    static void ResolversIncoming(volatile PartitionSortArguments* incoming);
    static void BuiltinsIncoming(volatile PartitionSortArguments* incoming);
    static void SharedBlocksIncoming(volatile PartitionSortArguments* incoming);
    static void TypeHandlersIncoming(volatile PartitionSortArguments* incoming);
    static void AudioEffectsIncoming(volatile PartitionSortArguments* incoming);
    static void GameplayEntriesIncoming(volatile PartitionSortArguments* incoming);
    static void GameplayKeysIncoming(volatile PartitionSortArguments* incoming);
    static void GameplayRecordsIncoming(volatile PartitionSortArguments* incoming);
    static void EffectDrawRecordsIncoming(volatile PartitionSortArguments* incoming);
    static void RequestWordsIncoming(volatile PartitionSortArguments* incoming);
    static void PursuitWordsIncoming(volatile PartitionSortArguments* incoming);
    static void RelocationsIncoming(volatile PartitionSortArguments* incoming);
    static void SortIncoming(volatile PartitionSortArguments* incoming,
                             const PartitionSortPlan& plan);
    static void SortRange(std::uintptr_t first, std::uintptr_t last, int ideal,
                          const PartitionSortPlan& plan);
};
struct PartitionSortEntries {
    static void Resolvers(void* first, void* last, int ideal);
    static void Builtins(void* first, void* last, int ideal);
    static void SharedBlocks(void* first, void* last, int ideal);
    static void TypeHandlers(void* first, void* last, int ideal);
    static unsigned AllTypeHandlers(void* first, void* last);
    static void AudioEffects(void* first, void* last, int ideal);
    static unsigned AllAudioEffects(void* first, void* last);
    static void GameplayEntries(void* first, void* last, int ideal);
    static unsigned AllGameplayEntries(void* first, void* last);
    static void GameplayKeys(void* first, void* last, int ideal);
    static unsigned AllGameplayKeys(void* first, void* last);
    static void GameplayRecords(void* first, void* last, int ideal);
    static unsigned AllGameplayRecords(void* first, void* last);
    static void EffectDrawRecords(void* first, void* last, int ideal);
    static unsigned AllEffectDrawRecords(void* first, void* last);
    static void RequestWords(void* first, void* last, int ideal);
    static unsigned AllRequestWords(void* first, void* last);
    static void PursuitWords(void* first, void* last, int ideal);
    static unsigned AllPursuitWords(void* first, void* last);
    static void Relocations(void* first, void* last, int ideal);
    static unsigned AllRelocations(void* first, void* last);
    // Raw transport only: the native full-range entries forward incidental EAX.
    static unsigned AllResolvers(void* first, void* last);
    static unsigned AllBuiltins(void* first, void* last);
    static unsigned AllSharedBlocks(void* first, void* last);
};
}  // namespace nfs::containers
