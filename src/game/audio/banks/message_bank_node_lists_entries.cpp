#include "game/audio/banks/message_bank_node_lists.h"
#include "core/hook.h"

namespace nfs::audio {
// These fronts borrow the original node word until WaitRegistryMutex returns.
// Ordinary helper arguments carry the held receiver and fixed list operation.
__attribute__((naked, noipa)) int NFS_THISCALL MessageBankNodeLists::Register0cLocked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $0\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push $12\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $16, %%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "ret $4\n\t"
        : : "i"(&MessageBankNodeLists::LockedIncoming) : "memory");
}
__attribute__((naked, noipa)) int NFS_THISCALL MessageBankNodeLists::Remove0cLocked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push $12\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $16, %%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "ret $4\n\t"
        : : "i"(&MessageBankNodeLists::LockedIncoming) : "memory");
}
__attribute__((naked, noipa)) int NFS_THISCALL MessageBankNodeLists::Register08Locked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $0\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push $8\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $16, %%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "ret $4\n\t"
        : : "i"(&MessageBankNodeLists::LockedIncoming) : "memory");
}
__attribute__((naked, noipa)) int NFS_THISCALL MessageBankNodeLists::Remove08Locked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push $8\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $16, %%esp\n\t"
        ".cfi_adjust_cfa_offset -16\n\t"
        "ret $4\n\t"
        : : "i"(&MessageBankNodeLists::LockedIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00831800, nfs::audio::MessageBankNodeLists::Register0cLocked);
NFS_DIAGNOSTIC_CODE(0x00831800, nfs::audio::MessageBankNodeLists::Register0cLocked);
NFS_BIND_CODE(0x00831820, nfs::audio::MessageBankNodeLists::Remove0cLocked);
NFS_DIAGNOSTIC_CODE(0x00831820, nfs::audio::MessageBankNodeLists::Remove0cLocked);
NFS_BIND_CODE(0x00831840, nfs::audio::MessageBankNodeLists::Register08Locked);
NFS_DIAGNOSTIC_CODE(0x00831840, nfs::audio::MessageBankNodeLists::Register08Locked);
NFS_BIND_CODE(0x00831860, nfs::audio::MessageBankNodeLists::Remove08Locked);
NFS_DIAGNOSTIC_CODE(0x00831860, nfs::audio::MessageBankNodeLists::Remove08Locked);
