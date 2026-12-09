#include "game/containers/partition_sort.h"
#include "core/hook.h"

namespace nfs::containers {
__attribute__((naked, noipa))
void PartitionSortEntries::Resolvers([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::ResolversIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllResolvers([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $3, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::Resolvers)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::Builtins([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::BuiltinsIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllBuiltins([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $3, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::Builtins)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::SharedBlocks([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::SharedBlocksIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllSharedBlocks([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $2, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::SharedBlocks)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::TypeHandlers([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::TypeHandlersIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllTypeHandlers([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $3, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::TypeHandlers)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::AudioEffects([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::AudioEffectsIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllAudioEffects([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $3, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::AudioEffects)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::GameplayEntries([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::GameplayEntriesIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllGameplayEntries([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $3, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::GameplayEntries)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::GameplayKeys([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::GameplayKeysIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllGameplayKeys([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $2, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::GameplayKeys)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::GameplayRecords([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::GameplayRecordsIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllGameplayRecords([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $2, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::GameplayRecords)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::EffectDrawRecords([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::EffectDrawRecordsIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllEffectDrawRecords([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $3, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::EffectDrawRecords)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::RequestWords([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::RequestWordsIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllRequestWords([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $2, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::RequestWords)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::PursuitWords([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::PursuitWordsIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllPursuitWords([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $2, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::PursuitWords)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
void PartitionSortEntries::Relocations([[maybe_unused]] void* first,
    [[maybe_unused]] void* last, [[maybe_unused]] int ideal) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "leal 4(%%esp), %%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSort::RelocationsIncoming)
        : "eax", "ecx", "edx", "memory");
}
__attribute__((naked, noipa))
unsigned PartitionSortEntries::AllRelocations([[maybe_unused]] void* first,
    [[maybe_unused]] void* last) {
    asm volatile(
        ".cfi_def_cfa %%esp, 4\n\t"
        "movl 8(%%esp), %%eax\n\t"
        "movl 4(%%esp), %%ecx\n\t"
        "movl %%eax, %%edx\n\t"
        "subl %%ecx, %%edx\n\t"
        "sarl $2, %%edx\n\t"
        "pushl %%edx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c[target]\n\t"
        "addl $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : [target] "i"(&PartitionSortEntries::Relocations)
        : "eax", "ecx", "edx", "memory");
}
}  // namespace nfs::containers
NFS_BIND_CODE(0x005d5ff0, nfs::containers::PartitionSortEntries::Resolvers);
NFS_DIAGNOSTIC_CODE(0x005d5ff0, nfs::containers::PartitionSortEntries::Resolvers);
NFS_BIND_CODE(0x005d60c0, nfs::containers::PartitionSortEntries::Builtins);
NFS_DIAGNOSTIC_CODE(0x005d60c0, nfs::containers::PartitionSortEntries::Builtins);
NFS_BIND_CODE(0x005d6190, nfs::containers::PartitionSortEntries::SharedBlocks);
NFS_DIAGNOSTIC_CODE(0x005d6190, nfs::containers::PartitionSortEntries::SharedBlocks);
NFS_BIND_CODE(0x005d63d0, nfs::containers::PartitionSortEntries::AllResolvers);
NFS_DIAGNOSTIC_CODE(0x005d63d0, nfs::containers::PartitionSortEntries::AllResolvers);
NFS_BIND_CODE(0x005d63f0, nfs::containers::PartitionSortEntries::AllBuiltins);
NFS_DIAGNOSTIC_CODE(0x005d63f0, nfs::containers::PartitionSortEntries::AllBuiltins);
NFS_BIND_CODE(0x005d6410, nfs::containers::PartitionSortEntries::AllSharedBlocks);
NFS_DIAGNOSTIC_CODE(0x005d6410, nfs::containers::PartitionSortEntries::AllSharedBlocks);
NFS_BIND_CODE(0x00458690, nfs::containers::PartitionSortEntries::TypeHandlers);
NFS_DIAGNOSTIC_CODE(0x00458690, nfs::containers::PartitionSortEntries::TypeHandlers);
NFS_BIND_CODE(0x004590f0, nfs::containers::PartitionSortEntries::AllTypeHandlers);
NFS_DIAGNOSTIC_CODE(0x004590f0, nfs::containers::PartitionSortEntries::AllTypeHandlers);
NFS_BIND_CODE(0x004cd280, nfs::containers::PartitionSortEntries::AudioEffects);
NFS_DIAGNOSTIC_CODE(0x004cd280, nfs::containers::PartitionSortEntries::AudioEffects);
NFS_BIND_CODE(0x004ce350, nfs::containers::PartitionSortEntries::AllAudioEffects);
NFS_DIAGNOSTIC_CODE(0x004ce350, nfs::containers::PartitionSortEntries::AllAudioEffects);
NFS_BIND_CODE(0x005ef060, nfs::containers::PartitionSortEntries::GameplayEntries);
NFS_DIAGNOSTIC_CODE(0x005ef060, nfs::containers::PartitionSortEntries::GameplayEntries);
NFS_BIND_CODE(0x005f16c0, nfs::containers::PartitionSortEntries::AllGameplayEntries);
NFS_DIAGNOSTIC_CODE(0x005f16c0, nfs::containers::PartitionSortEntries::AllGameplayEntries);
NFS_BIND_CODE(0x005ef130, nfs::containers::PartitionSortEntries::GameplayKeys);
NFS_DIAGNOSTIC_CODE(0x005ef130, nfs::containers::PartitionSortEntries::GameplayKeys);
NFS_BIND_CODE(0x005f16e0, nfs::containers::PartitionSortEntries::AllGameplayKeys);
NFS_DIAGNOSTIC_CODE(0x005f16e0, nfs::containers::PartitionSortEntries::AllGameplayKeys);
NFS_BIND_CODE(0x005ef200, nfs::containers::PartitionSortEntries::GameplayRecords);
NFS_DIAGNOSTIC_CODE(0x005ef200, nfs::containers::PartitionSortEntries::GameplayRecords);
NFS_BIND_CODE(0x005f1700, nfs::containers::PartitionSortEntries::AllGameplayRecords);
NFS_DIAGNOSTIC_CODE(0x005f1700, nfs::containers::PartitionSortEntries::AllGameplayRecords);
NFS_BIND_CODE(0x006e2ac0, nfs::containers::PartitionSortEntries::EffectDrawRecords);
NFS_DIAGNOSTIC_CODE(0x006e2ac0, nfs::containers::PartitionSortEntries::EffectDrawRecords);
NFS_BIND_CODE(0x006e2ef0, nfs::containers::PartitionSortEntries::AllEffectDrawRecords);
NFS_DIAGNOSTIC_CODE(0x006e2ef0, nfs::containers::PartitionSortEntries::AllEffectDrawRecords);
NFS_BIND_CODE(0x0070fbc0, nfs::containers::PartitionSortEntries::RequestWords);
NFS_DIAGNOSTIC_CODE(0x0070fbc0, nfs::containers::PartitionSortEntries::RequestWords);
NFS_BIND_CODE(0x007118c0, nfs::containers::PartitionSortEntries::AllRequestWords);
NFS_DIAGNOSTIC_CODE(0x007118c0, nfs::containers::PartitionSortEntries::AllRequestWords);
NFS_BIND_CODE(0x0070feb0, nfs::containers::PartitionSortEntries::PursuitWords);
NFS_DIAGNOSTIC_CODE(0x0070feb0, nfs::containers::PartitionSortEntries::PursuitWords);
NFS_BIND_CODE(0x00711930, nfs::containers::PartitionSortEntries::AllPursuitWords);
NFS_DIAGNOSTIC_CODE(0x00711930, nfs::containers::PartitionSortEntries::AllPursuitWords);
NFS_BIND_CODE(0x0072eed0, nfs::containers::PartitionSortEntries::Relocations);
NFS_DIAGNOSTIC_CODE(0x0072eed0, nfs::containers::PartitionSortEntries::Relocations);
NFS_BIND_CODE(0x0072f3e0, nfs::containers::PartitionSortEntries::AllRelocations);
NFS_DIAGNOSTIC_CODE(0x0072f3e0, nfs::containers::PartitionSortEntries::AllRelocations);
