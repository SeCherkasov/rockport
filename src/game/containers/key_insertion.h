#pragma once

namespace nfs::containers {
// Insertion scheduling over records whose first DWORD is the ordering key.
// Relocations use signed keys; the remaining profiles use unsigned keys.
class KeyInsertion {
public:
    static void SortTypeHandlers(void* first, void* last);
    static void SortGameplayEntries(void* first, void* last);
    static void SortAudioEffects(void* first, void* last);
    static void SortResolvers(void* first, void* last);
    static void SortBuiltins(void* first, void* last);
    static void SortGameplayKeys(void* first, void* last);
    static void SortGameplayRecords(void* first, void* last);
    static void SortRelocations(void* first, void* last);
    static void SortRequestWords(void* first, void* last);
    static void SortPursuitWords(void* first, void* last);
};
}  // namespace nfs::containers
