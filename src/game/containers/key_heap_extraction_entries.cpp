#include "game/containers/key_heap_ordering.h"
#include "core/hook.h"

namespace nfs::containers {
extern "C" unsigned KeyHeapExtractTypeHandlersTo(const volatile KeyHeapExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractTypeHandlersToIncoming(arguments);
}
__attribute__((naked)) unsigned ExtractTypeHandlersToFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapExtractTypeHandlersTo));
}


extern "C" unsigned KeyHeapExtractAudioEffectsTo(const volatile KeyHeapExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractAudioEffectsToIncoming(arguments);
}
__attribute__((naked)) unsigned ExtractAudioEffectsToFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapExtractAudioEffectsTo));
}



extern "C" unsigned KeyHeapExtractGameplayEntriesTo(const volatile KeyHeapExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractGameplayEntriesToIncoming(arguments);
}
__attribute__((naked)) unsigned ExtractGameplayEntriesToFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapExtractGameplayEntriesTo));
}






extern "C" unsigned KeyHeapExtractEffectDrawRecordsTo(const volatile KeyHeapExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractEffectDrawRecordsToIncoming(arguments);
}
__attribute__((naked)) unsigned ExtractEffectDrawRecordsToFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapExtractEffectDrawRecordsTo));
}



}  // namespace nfs::containers

NFS_BIND_CODE(0x00455770, nfs::containers::ExtractTypeHandlersToFront);
NFS_DIAGNOSTIC_CODE(0x00455770, nfs::containers::ExtractTypeHandlersToFront);
NFS_BIND_CODE(0x004572e0, nfs::containers::KeyHeapOrdering::PopTypeHandlersIfMultiple);
NFS_DIAGNOSTIC_CODE(0x004572e0, nfs::containers::KeyHeapOrdering::PopTypeHandlersIfMultiple);
NFS_BIND_CODE(0x004c74b0, nfs::containers::ExtractAudioEffectsToFront);
NFS_DIAGNOSTIC_CODE(0x004c74b0, nfs::containers::ExtractAudioEffectsToFront);
NFS_BIND_CODE(0x004c9c70, nfs::containers::KeyHeapOrdering::PopAudioEffects);
NFS_DIAGNOSTIC_CODE(0x004c9c70, nfs::containers::KeyHeapOrdering::PopAudioEffects);
NFS_BIND_CODE(0x004cbc10, nfs::containers::KeyHeapOrdering::PopAudioEffectsIfMultiple);
NFS_DIAGNOSTIC_CODE(0x004cbc10, nfs::containers::KeyHeapOrdering::PopAudioEffectsIfMultiple);
NFS_BIND_CODE(0x005e7f50, nfs::containers::ExtractGameplayEntriesToFront);
NFS_DIAGNOSTIC_CODE(0x005e7f50, nfs::containers::ExtractGameplayEntriesToFront);
NFS_BIND_CODE(0x005ed530, nfs::containers::KeyHeapOrdering::PopGameplayEntriesIfMultiple);
NFS_DIAGNOSTIC_CODE(0x005ed530, nfs::containers::KeyHeapOrdering::PopGameplayEntriesIfMultiple);
NFS_BIND_CODE(0x005d5100, nfs::containers::KeyHeapOrdering::PopResolvers);
NFS_DIAGNOSTIC_CODE(0x005d5100, nfs::containers::KeyHeapOrdering::PopResolvers);
NFS_BIND_CODE(0x005d58e0, nfs::containers::KeyHeapOrdering::PopResolversIfMultiple);
NFS_DIAGNOSTIC_CODE(0x005d58e0, nfs::containers::KeyHeapOrdering::PopResolversIfMultiple);
NFS_BIND_CODE(0x005d5140, nfs::containers::KeyHeapOrdering::PopBuiltins);
NFS_DIAGNOSTIC_CODE(0x005d5140, nfs::containers::KeyHeapOrdering::PopBuiltins);
NFS_BIND_CODE(0x005d5930, nfs::containers::KeyHeapOrdering::PopBuiltinsIfMultiple);
NFS_DIAGNOSTIC_CODE(0x005d5930, nfs::containers::KeyHeapOrdering::PopBuiltinsIfMultiple);
NFS_BIND_CODE(0x006da270, nfs::containers::ExtractEffectDrawRecordsToFront);
NFS_DIAGNOSTIC_CODE(0x006da270, nfs::containers::ExtractEffectDrawRecordsToFront);
NFS_BIND_CODE(0x006ddbd0, nfs::containers::KeyHeapOrdering::PopEffectDrawRecords);
NFS_DIAGNOSTIC_CODE(0x006ddbd0, nfs::containers::KeyHeapOrdering::PopEffectDrawRecords);
NFS_BIND_CODE(0x006e25f0, nfs::containers::KeyHeapOrdering::PopEffectDrawRecordsIfMultiple);
NFS_DIAGNOSTIC_CODE(0x006e25f0, nfs::containers::KeyHeapOrdering::PopEffectDrawRecordsIfMultiple);

NFS_BIND_CODE(0x00456990, nfs::containers::KeyHeapOrdering::PopTypeHandlers);
NFS_DIAGNOSTIC_CODE(0x00456990, nfs::containers::KeyHeapOrdering::PopTypeHandlers);
