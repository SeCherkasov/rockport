#include "game/containers/key_heap_ordering.h"
#include "core/hook.h"

namespace nfs::containers {
extern "C" unsigned KeyHeapLiftTypeHandlers(const volatile KeyHeapLiftPairsArguments* arguments) {
    return KeyHeapOrdering::LiftTypeHandlersIncoming(arguments);
}
__attribute__((naked)) unsigned LiftTypeHandlersFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapLiftTypeHandlers));
}

extern "C" unsigned KeyHeapLiftAudioEffects(const volatile KeyHeapLiftPairsArguments* arguments) {
    return KeyHeapOrdering::LiftAudioEffectsIncoming(arguments);
}
__attribute__((naked)) unsigned LiftAudioEffectsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapLiftAudioEffects));
}

extern "C" unsigned KeyHeapLiftGameplayEntries(const volatile KeyHeapLiftPairsArguments* arguments) {
    return KeyHeapOrdering::LiftGameplayEntriesIncoming(arguments);
}
__attribute__((naked)) unsigned LiftGameplayEntriesFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapLiftGameplayEntries));
}

extern "C" unsigned KeyHeapLiftResolvers(const volatile KeyHeapLiftPairsArguments* arguments) {
    return KeyHeapOrdering::LiftResolversIncoming(arguments);
}
__attribute__((naked)) unsigned LiftResolversFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapLiftResolvers));
}

extern "C" unsigned KeyHeapLiftBuiltins(const volatile KeyHeapLiftPairsArguments* arguments) {
    return KeyHeapOrdering::LiftBuiltinsIncoming(arguments);
}
__attribute__((naked)) unsigned LiftBuiltinsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapLiftBuiltins));
}

extern "C" unsigned KeyHeapLiftEffectDrawRecords(const volatile KeyHeapLiftPairsArguments* arguments) {
    return KeyHeapOrdering::LiftEffectDrawRecordsIncoming(arguments);
}
__attribute__((naked)) unsigned LiftEffectDrawRecordsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapLiftEffectDrawRecords));
}

extern "C" unsigned KeyHeapLiftGameplayKeys(const volatile KeyHeapLiftWordsArguments* arguments) {
    return KeyHeapOrdering::LiftGameplayKeysIncoming(arguments);
}
__attribute__((naked)) unsigned LiftGameplayKeysFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapLiftGameplayKeys));
}

extern "C" unsigned KeyHeapLiftGameplayRecords(const volatile KeyHeapLiftWordsArguments* arguments) {
    return KeyHeapOrdering::LiftGameplayRecordsIncoming(arguments);
}
__attribute__((naked)) unsigned LiftGameplayRecordsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapLiftGameplayRecords));
}

extern "C" unsigned KeyHeapLiftRelocations(const volatile KeyHeapLiftWordsArguments* arguments) {
    return KeyHeapOrdering::LiftRelocationsIncoming(arguments);
}
__attribute__((naked)) unsigned LiftRelocationsFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapLiftRelocations));
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x00453640, nfs::containers::LiftTypeHandlersFront);
NFS_DIAGNOSTIC_CODE(0x00453640, nfs::containers::LiftTypeHandlersFront);
NFS_BIND_CODE(0x004c1b30, nfs::containers::LiftAudioEffectsFront);
NFS_DIAGNOSTIC_CODE(0x004c1b30, nfs::containers::LiftAudioEffectsFront);
NFS_BIND_CODE(0x005e2330, nfs::containers::LiftGameplayEntriesFront);
NFS_DIAGNOSTIC_CODE(0x005e2330, nfs::containers::LiftGameplayEntriesFront);
NFS_BIND_CODE(0x005d1a60, nfs::containers::LiftResolversFront);
NFS_DIAGNOSTIC_CODE(0x005d1a60, nfs::containers::LiftResolversFront);
NFS_BIND_CODE(0x005d1bb0, nfs::containers::LiftBuiltinsFront);
NFS_DIAGNOSTIC_CODE(0x005d1bb0, nfs::containers::LiftBuiltinsFront);
NFS_BIND_CODE(0x006ced30, nfs::containers::LiftEffectDrawRecordsFront);
NFS_DIAGNOSTIC_CODE(0x006ced30, nfs::containers::LiftEffectDrawRecordsFront);
NFS_BIND_CODE(0x005e2440, nfs::containers::LiftGameplayKeysFront);
NFS_DIAGNOSTIC_CODE(0x005e2440, nfs::containers::LiftGameplayKeysFront);
NFS_BIND_CODE(0x005e2490, nfs::containers::LiftGameplayRecordsFront);
NFS_DIAGNOSTIC_CODE(0x005e2490, nfs::containers::LiftGameplayRecordsFront);
NFS_BIND_CODE(0x007265e0, nfs::containers::LiftRelocationsFront);
NFS_DIAGNOSTIC_CODE(0x007265e0, nfs::containers::LiftRelocationsFront);
