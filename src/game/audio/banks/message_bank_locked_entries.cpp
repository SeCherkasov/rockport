#include "game/audio/banks/message_bank_runtime.h"
#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) void NFS_THISCALL MessageBankNodeLists::SendAll(void*, unsigned) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $4\n\t"
        : : "i"(&MessageBankNodeLists::SendIncoming) : "memory");
}
__attribute__((naked, noipa)) void* MessageBankRuntime::AllocateNodeLocked(unsigned) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&MessageBankRuntime::AllocateNodeIncoming) : "memory");
}
__attribute__((naked, noipa)) int NFS_THISCALL MessageBankDirectoryLookup::FindFunctionLocked(void*, const void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret $4\n\t"
        : : "i"(&MessageBankDirectoryLookup::FunctionLockedIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::ForwardLocked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $4, %%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::ForwardIncoming) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00830f0b, nfs::audio::MessageBankNodeLists::SendAll);
NFS_DIAGNOSTIC_CODE(0x00830f0b, nfs::audio::MessageBankNodeLists::SendAll);
NFS_BIND_CODE(0x00830fba, nfs::audio::MessageBankRuntime::AllocateNode);
NFS_DIAGNOSTIC_CODE(0x00830fba, nfs::audio::MessageBankRuntime::AllocateNode);
NFS_BIND_CODE(0x00831514, nfs::audio::MessageBankRuntime::ReleaseNode);
NFS_DIAGNOSTIC_CODE(0x00831514, nfs::audio::MessageBankRuntime::ReleaseNode);
NFS_BIND_CODE(0x00831667, nfs::audio::MessageBankRuntime::AllocateNodeLocked);
NFS_DIAGNOSTIC_CODE(0x00831667, nfs::audio::MessageBankRuntime::AllocateNodeLocked);
NFS_BIND_CODE(0x0083191c, nfs::audio::MessageBankRuntime::CreateSecondary);
NFS_DIAGNOSTIC_CODE(0x0083191c, nfs::audio::MessageBankRuntime::CreateSecondary);
NFS_BIND_CODE(0x0083196b, nfs::audio::MessageBankDirectoryLookup::FindFunctionLocked);
NFS_DIAGNOSTIC_CODE(0x0083196b, nfs::audio::MessageBankDirectoryLookup::FindFunctionLocked);
NFS_BIND_CODE(0x00831aaf, nfs::audio::MessageBankNodeLists::ForwardLocked);
NFS_DIAGNOSTIC_CODE(0x00831aaf, nfs::audio::MessageBankNodeLists::ForwardLocked);
