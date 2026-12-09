#include "game/containers/key_heap_ordering.h"
#include "core/hook.h"

namespace nfs::containers {
extern "C" unsigned KeyHeapRestoreTypeHandlers(const volatile KeyHeapPairsArguments* arguments) {
    return KeyHeapOrdering::RestoreTypeHandlersIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreTypeHandlersFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreTypeHandlers));
}

extern "C" unsigned KeyHeapRestoreAudioEffects(const volatile KeyHeapPairsArguments* arguments) {
    return KeyHeapOrdering::RestoreAudioEffectsIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreAudioEffectsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreAudioEffects));
}

extern "C" unsigned KeyHeapRestoreGameplayEntries(const volatile KeyHeapPairsArguments* arguments) {
    return KeyHeapOrdering::RestoreGameplayEntriesIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreGameplayEntriesFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreGameplayEntries));
}

extern "C" unsigned KeyHeapRestoreResolvers(const volatile KeyHeapPairsArguments* arguments) {
    return KeyHeapOrdering::RestoreResolversIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreResolversFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreResolvers));
}

extern "C" unsigned KeyHeapRestoreBuiltins(const volatile KeyHeapPairsArguments* arguments) {
    return KeyHeapOrdering::RestoreBuiltinsIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreBuiltinsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreBuiltins));
}

extern "C" unsigned KeyHeapRestoreEffectDrawRecords(const volatile KeyHeapPairsArguments* arguments) {
    return KeyHeapOrdering::RestoreEffectDrawRecordsIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreEffectDrawRecordsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreEffectDrawRecords));
}

extern "C" unsigned KeyHeapRestoreGameplayKeys(const volatile KeyHeapWordsArguments* arguments) {
    return KeyHeapOrdering::RestoreGameplayKeysIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreGameplayKeysFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreGameplayKeys));
}

extern "C" unsigned KeyHeapRestoreGameplayRecords(const volatile KeyHeapWordsArguments* arguments) {
    return KeyHeapOrdering::RestoreGameplayRecordsIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreGameplayRecordsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreGameplayRecords));
}

extern "C" unsigned KeyHeapRestoreRequestWords(const volatile KeyHeapWordsArguments* arguments) {
    return KeyHeapOrdering::RestoreRequestWordsIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreRequestWordsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreRequestWords));
}

extern "C" unsigned KeyHeapRestorePursuitWords(const volatile KeyHeapWordsArguments* arguments) {
    return KeyHeapOrdering::RestorePursuitWordsIncoming(arguments);
}
__attribute__((naked)) unsigned RestorePursuitWordsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestorePursuitWords));
}

extern "C" unsigned KeyHeapRestoreRelocations(const volatile KeyHeapWordsArguments* arguments) {
    return KeyHeapOrdering::RestoreRelocationsIncoming(arguments);
}
__attribute__((naked)) unsigned RestoreRelocationsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapRestoreRelocations));
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x004556d0, nfs::containers::RestoreTypeHandlersFront);
NFS_DIAGNOSTIC_CODE(0x004556d0, nfs::containers::RestoreTypeHandlersFront);
NFS_BIND_CODE(0x004c7420, nfs::containers::RestoreAudioEffectsFront);
NFS_DIAGNOSTIC_CODE(0x004c7420, nfs::containers::RestoreAudioEffectsFront);
NFS_BIND_CODE(0x005e7d60, nfs::containers::RestoreGameplayEntriesFront);
NFS_DIAGNOSTIC_CODE(0x005e7d60, nfs::containers::RestoreGameplayEntriesFront);
NFS_BIND_CODE(0x005d3870, nfs::containers::RestoreResolversFront);
NFS_DIAGNOSTIC_CODE(0x005d3870, nfs::containers::RestoreResolversFront);
NFS_BIND_CODE(0x005d3910, nfs::containers::RestoreBuiltinsFront);
NFS_DIAGNOSTIC_CODE(0x005d3910, nfs::containers::RestoreBuiltinsFront);
NFS_BIND_CODE(0x006da1d0, nfs::containers::RestoreEffectDrawRecordsFront);
NFS_DIAGNOSTIC_CODE(0x006da1d0, nfs::containers::RestoreEffectDrawRecordsFront);
NFS_BIND_CODE(0x005e7e30, nfs::containers::RestoreGameplayKeysFront);
NFS_DIAGNOSTIC_CODE(0x005e7e30, nfs::containers::RestoreGameplayKeysFront);
NFS_BIND_CODE(0x005e7ed0, nfs::containers::RestoreGameplayRecordsFront);
NFS_DIAGNOSTIC_CODE(0x005e7ed0, nfs::containers::RestoreGameplayRecordsFront);
NFS_BIND_CODE(0x007096a0, nfs::containers::RestoreRequestWordsFront);
NFS_DIAGNOSTIC_CODE(0x007096a0, nfs::containers::RestoreRequestWordsFront);
NFS_BIND_CODE(0x00709870, nfs::containers::RestorePursuitWordsFront);
NFS_DIAGNOSTIC_CODE(0x00709870, nfs::containers::RestorePursuitWordsFront);
NFS_BIND_CODE(0x0072b6d0, nfs::containers::RestoreRelocationsFront);
NFS_DIAGNOSTIC_CODE(0x0072b6d0, nfs::containers::RestoreRelocationsFront);
