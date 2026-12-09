#pragma once

namespace nfs::containers {
// Heap construction and extraction scheduling for first-word keyed ranges.
struct KeyHeapWordsArguments {
    void* first;
    int hole;
    int count;
    unsigned value;
};
struct KeyHeapPairsArguments {
    void* first;
    int hole;
    int count;
    unsigned low;
    unsigned high;
};

struct KeyHeapLiftWordsArguments {
    void* first;
    int hole;
    int top;
    unsigned value;
};
struct KeyHeapLiftPairsArguments {
    void* first;
    int hole;
    int top;
    unsigned low;
    unsigned high;
};

struct KeyHeapExtractionArguments {
    void* first;
    void* last;
    void* result;
    unsigned low;
    unsigned high;
};

struct KeyHeapWordExtractionArguments {
    void* first;
    void* last;
    void* result;
    unsigned value;
};

// Physical pivot arguments: native reuses first as a persistent scratch cell.
struct __attribute__((may_alias)) KeyHeapPivotArguments {
    void* first;
    void* middle;
    void* last;
};

class KeyHeapOrdering {
public:
    static void* SelectPairPivot(void* first, void* middle, void* last);
    static void* SelectPairPivotIncoming(volatile KeyHeapPivotArguments* arguments);
    static unsigned ExtractResolversTo(void* first, void* last, void* result, unsigned low, unsigned high);
    static unsigned ExtractResolversToIncoming(const volatile KeyHeapExtractionArguments* arguments);
    static unsigned ExtractBuiltinsTo(void* first, void* last, void* result, unsigned low, unsigned high);
    static unsigned ExtractBuiltinsToIncoming(const volatile KeyHeapExtractionArguments* arguments);
    static unsigned PopTypeHandlers(void* first, void* last);
    static unsigned PopRelocationsIfMultiple(void* first, void* last);
    static unsigned ExtractGameplayKeysTo(void* first, void* last, void* result, unsigned value);
    static unsigned ExtractGameplayKeysToIncoming(const volatile KeyHeapWordExtractionArguments* arguments);
    static unsigned ExtractGameplayRecordsTo(void* first, void* last, void* result, unsigned value);
    static unsigned ExtractGameplayRecordsToIncoming(const volatile KeyHeapWordExtractionArguments* arguments);
    static unsigned ExtractRequestWordsTo(void* first, void* last, void* result, unsigned value);
    static unsigned ExtractRequestWordsToIncoming(const volatile KeyHeapWordExtractionArguments* arguments);
    static unsigned ExtractPursuitWordsTo(void* first, void* last, void* result, unsigned value);
    static unsigned ExtractPursuitWordsToIncoming(const volatile KeyHeapWordExtractionArguments* arguments);
    static unsigned ExtractRelocationsTo(void* first, void* last, void* result, unsigned value);
    static unsigned ExtractRelocationsToIncoming(const volatile KeyHeapWordExtractionArguments* arguments);
    static unsigned PopGameplayKeys(void* first, void* last);
    static unsigned PopGameplayRecords(void* first, void* last);
    static unsigned PopRequestWords(void* first, void* last);
    static unsigned PopPursuitWords(void* first, void* last);
    static unsigned PopRelocations(void* first, void* last);
    static unsigned PopGameplayKeysIfMultiple(void* first, void* last);
    static unsigned PopGameplayRecordsIfMultiple(void* first, void* last);
    static unsigned PopRequestWordsIfMultiple(void* first, void* last);
    static unsigned PopPursuitWordsIfMultiple(void* first, void* last);
    static unsigned ExtractTypeHandlersTo(void* first, void* last, void* result, unsigned low, unsigned high);
    static unsigned ExtractTypeHandlersToIncoming(const volatile KeyHeapExtractionArguments* arguments);
    static unsigned PopTypeHandlersIfMultiple(void* first, void* last);
    static unsigned ExtractAudioEffectsTo(void* first, void* last, void* result, unsigned low, unsigned high);
    static unsigned ExtractAudioEffectsToIncoming(const volatile KeyHeapExtractionArguments* arguments);
    static unsigned PopAudioEffects(void* first, void* last);
    static unsigned PopAudioEffectsIfMultiple(void* first, void* last);
    static unsigned ExtractGameplayEntriesTo(void* first, void* last, void* result, unsigned low, unsigned high);
    static unsigned ExtractGameplayEntriesToIncoming(const volatile KeyHeapExtractionArguments* arguments);
    static unsigned PopGameplayEntriesIfMultiple(void* first, void* last);
    static unsigned PopResolvers(void* first, void* last);
    static unsigned PopResolversIfMultiple(void* first, void* last);
    static unsigned PopBuiltins(void* first, void* last);
    static unsigned PopBuiltinsIfMultiple(void* first, void* last);
    static unsigned ExtractEffectDrawRecordsTo(void* first, void* last, void* result, unsigned low, unsigned high);
    static unsigned ExtractEffectDrawRecordsToIncoming(const volatile KeyHeapExtractionArguments* arguments);
    static unsigned PopEffectDrawRecords(void* first, void* last);
    static unsigned PopEffectDrawRecordsIfMultiple(void* first, void* last);
    static unsigned LiftTypeHandlers(void* first, int hole, int top, unsigned low, unsigned high);
    static unsigned LiftTypeHandlersIncoming(const volatile KeyHeapLiftPairsArguments* arguments);
    static unsigned LiftAudioEffects(void* first, int hole, int top, unsigned low, unsigned high);
    static unsigned LiftAudioEffectsIncoming(const volatile KeyHeapLiftPairsArguments* arguments);
    static unsigned LiftGameplayEntries(void* first, int hole, int top, unsigned low, unsigned high);
    static unsigned LiftGameplayEntriesIncoming(const volatile KeyHeapLiftPairsArguments* arguments);
    static unsigned LiftResolvers(void* first, int hole, int top, unsigned low, unsigned high);
    static unsigned LiftResolversIncoming(const volatile KeyHeapLiftPairsArguments* arguments);
    static unsigned LiftBuiltins(void* first, int hole, int top, unsigned low, unsigned high);
    static unsigned LiftBuiltinsIncoming(const volatile KeyHeapLiftPairsArguments* arguments);
    static unsigned LiftEffectDrawRecords(void* first, int hole, int top, unsigned low, unsigned high);
    static unsigned LiftEffectDrawRecordsIncoming(const volatile KeyHeapLiftPairsArguments* arguments);
    static unsigned LiftGameplayKeys(void* first, int hole, int top, unsigned low);
    static unsigned LiftGameplayKeysIncoming(const volatile KeyHeapLiftWordsArguments* arguments);
    static unsigned LiftGameplayRecords(void* first, int hole, int top, unsigned low);
    static unsigned LiftGameplayRecordsIncoming(const volatile KeyHeapLiftWordsArguments* arguments);
    static unsigned LiftRelocations(void* first, int hole, int top, unsigned low);
    static unsigned LiftRelocationsIncoming(const volatile KeyHeapLiftWordsArguments* arguments);
    static unsigned RestoreTypeHandlers(void* first, int hole, int count, unsigned low, unsigned high);
    static unsigned RestoreTypeHandlersIncoming(const volatile KeyHeapPairsArguments* arguments);
    static unsigned RestoreAudioEffects(void* first, int hole, int count, unsigned low, unsigned high);
    static unsigned RestoreAudioEffectsIncoming(const volatile KeyHeapPairsArguments* arguments);
    static unsigned RestoreGameplayEntries(void* first, int hole, int count, unsigned low, unsigned high);
    static unsigned RestoreGameplayEntriesIncoming(const volatile KeyHeapPairsArguments* arguments);
    static unsigned RestoreResolvers(void* first, int hole, int count, unsigned low, unsigned high);
    static unsigned RestoreResolversIncoming(const volatile KeyHeapPairsArguments* arguments);
    static unsigned RestoreBuiltins(void* first, int hole, int count, unsigned low, unsigned high);
    static unsigned RestoreBuiltinsIncoming(const volatile KeyHeapPairsArguments* arguments);
    static unsigned RestoreEffectDrawRecords(void* first, int hole, int count, unsigned low, unsigned high);
    static unsigned RestoreEffectDrawRecordsIncoming(const volatile KeyHeapPairsArguments* arguments);
    static unsigned RestoreGameplayKeys(void* first, int hole, int count, unsigned low);
    static unsigned RestoreGameplayKeysIncoming(const volatile KeyHeapWordsArguments* arguments);
    static unsigned RestoreGameplayRecords(void* first, int hole, int count, unsigned low);
    static unsigned RestoreGameplayRecordsIncoming(const volatile KeyHeapWordsArguments* arguments);
    static unsigned RestoreRequestWords(void* first, int hole, int count, unsigned low);
    static unsigned RestoreRequestWordsIncoming(const volatile KeyHeapWordsArguments* arguments);
    static unsigned RestorePursuitWords(void* first, int hole, int count, unsigned low);
    static unsigned RestorePursuitWordsIncoming(const volatile KeyHeapWordsArguments* arguments);
    static unsigned RestoreRelocations(void* first, int hole, int count, unsigned low);
    static unsigned RestoreRelocationsIncoming(const volatile KeyHeapWordsArguments* arguments);
    static void MakeTypeHandlers(void* first, void* last);
    static void SortTypeHandlers(void* first, void* last);
    static void MakeAudioEffects(void* first, void* last);
    static void SortAudioEffects(void* first, void* last);
    static void MakeGameplayEntries(void* first, void* last);
    static void SortGameplayEntries(void* first, void* last);
    static void MakeResolvers(void* first, void* last);
    static void SortResolvers(void* first, void* last);
    static void MakeBuiltins(void* first, void* last);
    static void SortBuiltins(void* first, void* last);
    static void MakeEffectDrawRecords(void* first, void* last);
    static void SortEffectDrawRecords(void* first, void* last);
    static void MakeGameplayKeys(void* first, void* last);
    static void SortGameplayKeys(void* first, void* last);
    static void MakeGameplayRecords(void* first, void* last);
    static void SortGameplayRecords(void* first, void* last);
    static void MakeRequestWords(void* first, void* last);
    static void SortRequestWords(void* first, void* last);
    static void MakePursuitWords(void* first, void* last);
    static void SortPursuitWords(void* first, void* last);
    static void MakeRelocations(void* first, void* last);
    static void SortRelocations(void* first, void* last);
};
}  // namespace nfs::containers
