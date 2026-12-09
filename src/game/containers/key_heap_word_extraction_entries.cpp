#include "game/containers/key_heap_ordering.h"
#include "core/hook.h"

namespace nfs::containers {
extern "C" unsigned KeyHeapExtractGameplayKeysTo(const volatile KeyHeapWordExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractGameplayKeysToIncoming(arguments);
}
__attribute__((naked)) unsigned ExtractGameplayKeysToFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapExtractGameplayKeysTo));
}

extern "C" unsigned KeyHeapExtractGameplayRecordsTo(const volatile KeyHeapWordExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractGameplayRecordsToIncoming(arguments);
}
__attribute__((naked)) unsigned ExtractGameplayRecordsToFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapExtractGameplayRecordsTo));
}

extern "C" unsigned KeyHeapExtractRequestWordsTo(const volatile KeyHeapWordExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractRequestWordsToIncoming(arguments);
}
__attribute__((naked)) unsigned ExtractRequestWordsToFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapExtractRequestWordsTo));
}

extern "C" unsigned KeyHeapExtractPursuitWordsTo(const volatile KeyHeapWordExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractPursuitWordsToIncoming(arguments);
}
__attribute__((naked)) unsigned ExtractPursuitWordsToFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapExtractPursuitWordsTo));
}

extern "C" unsigned KeyHeapExtractRelocationsTo(const volatile KeyHeapWordExtractionArguments* arguments) {
    return KeyHeapOrdering::ExtractRelocationsToIncoming(arguments);
}
__attribute__((naked)) unsigned ExtractRelocationsToFront() {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&KeyHeapExtractRelocationsTo));
}

}  // namespace nfs::containers

NFS_BIND_CODE(0x005e7f90, nfs::containers::ExtractGameplayKeysToFront);
NFS_DIAGNOSTIC_CODE(0x005e7f90, nfs::containers::ExtractGameplayKeysToFront);
NFS_BIND_CODE(0x005e7fc0, nfs::containers::ExtractGameplayRecordsToFront);
NFS_DIAGNOSTIC_CODE(0x005e7fc0, nfs::containers::ExtractGameplayRecordsToFront);
NFS_BIND_CODE(0x00709910, nfs::containers::ExtractRequestWordsToFront);
NFS_DIAGNOSTIC_CODE(0x00709910, nfs::containers::ExtractRequestWordsToFront);
NFS_BIND_CODE(0x007099c0, nfs::containers::ExtractPursuitWordsToFront);
NFS_DIAGNOSTIC_CODE(0x007099c0, nfs::containers::ExtractPursuitWordsToFront);
NFS_BIND_CODE(0x0072b750, nfs::containers::ExtractRelocationsToFront);
NFS_DIAGNOSTIC_CODE(0x0072b750, nfs::containers::ExtractRelocationsToFront);
NFS_BIND_CODE(0x005eb400, nfs::containers::KeyHeapOrdering::PopGameplayKeys);
NFS_DIAGNOSTIC_CODE(0x005eb400, nfs::containers::KeyHeapOrdering::PopGameplayKeys);
NFS_BIND_CODE(0x005eb430, nfs::containers::KeyHeapOrdering::PopGameplayRecords);
NFS_DIAGNOSTIC_CODE(0x005eb430, nfs::containers::KeyHeapOrdering::PopGameplayRecords);
NFS_BIND_CODE(0x0070c200, nfs::containers::KeyHeapOrdering::PopRequestWords);
NFS_DIAGNOSTIC_CODE(0x0070c200, nfs::containers::KeyHeapOrdering::PopRequestWords);
NFS_BIND_CODE(0x0070c2d0, nfs::containers::KeyHeapOrdering::PopPursuitWords);
NFS_DIAGNOSTIC_CODE(0x0070c2d0, nfs::containers::KeyHeapOrdering::PopPursuitWords);
NFS_BIND_CODE(0x0072d440, nfs::containers::KeyHeapOrdering::PopRelocations);
NFS_DIAGNOSTIC_CODE(0x0072d440, nfs::containers::KeyHeapOrdering::PopRelocations);
NFS_BIND_CODE(0x005ed580, nfs::containers::KeyHeapOrdering::PopGameplayKeysIfMultiple);
NFS_DIAGNOSTIC_CODE(0x005ed580, nfs::containers::KeyHeapOrdering::PopGameplayKeysIfMultiple);
NFS_BIND_CODE(0x005ed5c0, nfs::containers::KeyHeapOrdering::PopGameplayRecordsIfMultiple);
NFS_DIAGNOSTIC_CODE(0x005ed5c0, nfs::containers::KeyHeapOrdering::PopGameplayRecordsIfMultiple);
NFS_BIND_CODE(0x0070e2d0, nfs::containers::KeyHeapOrdering::PopRequestWordsIfMultiple);
NFS_DIAGNOSTIC_CODE(0x0070e2d0, nfs::containers::KeyHeapOrdering::PopRequestWordsIfMultiple);
NFS_BIND_CODE(0x0070e390, nfs::containers::KeyHeapOrdering::PopPursuitWordsIfMultiple);
NFS_DIAGNOSTIC_CODE(0x0070e390, nfs::containers::KeyHeapOrdering::PopPursuitWordsIfMultiple);

NFS_BIND_CODE(0x0072e750, nfs::containers::KeyHeapOrdering::PopRelocationsIfMultiple);
NFS_DIAGNOSTIC_CODE(0x0072e750, nfs::containers::KeyHeapOrdering::PopRelocationsIfMultiple);
