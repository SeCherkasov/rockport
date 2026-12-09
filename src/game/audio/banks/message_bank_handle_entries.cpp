#include "game/audio/banks/message_bank_node_lists.h"
#include "game/audio/banks/message_bank_directory_lookup.h"
#include "game/audio/banks/message_bank_runtime.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankNodeLists::PushHandleLocked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $%c1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::HandleIncoming),
            "i"(static_cast<unsigned>(HandleOperation::Push)) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::RemoveHandleLocked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $%c1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::HandleIncoming),
            "i"(static_cast<unsigned>(HandleOperation::Remove)) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::RemoveAlternateHandleLocked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $%c1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::HandleIncoming),
            "i"(static_cast<unsigned>(HandleOperation::RemoveAlternate)) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::SetWatchedLocked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $%c1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::HandleIncoming),
            "i"(static_cast<unsigned>(HandleOperation::SetWatched)) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::RemoveWatcherLocked(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $%c1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::HandleIncoming),
            "i"(static_cast<unsigned>(HandleOperation::RemoveWatcher)) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x00831a4a, nfs::audio::MessageBankNodeLists::PushHandleLocked);
NFS_DIAGNOSTIC_CODE(0x00831a4a, nfs::audio::MessageBankNodeLists::PushHandleLocked);
NFS_BIND_CODE(0x00831a6a, nfs::audio::MessageBankNodeLists::RemoveHandleLocked);
NFS_DIAGNOSTIC_CODE(0x00831a6a, nfs::audio::MessageBankNodeLists::RemoveHandleLocked);
NFS_BIND_CODE(0x00831acf, nfs::audio::MessageBankNodeLists::RemoveAlternateHandleLocked);
NFS_DIAGNOSTIC_CODE(0x00831acf, nfs::audio::MessageBankNodeLists::RemoveAlternateHandleLocked);
NFS_BIND_CODE(0x00831aef, nfs::audio::MessageBankNodeLists::SetWatchedLocked);
NFS_DIAGNOSTIC_CODE(0x00831aef, nfs::audio::MessageBankNodeLists::SetWatchedLocked);
NFS_BIND_CODE(0x00831b2f, nfs::audio::MessageBankNodeLists::RemoveWatcherLocked);
NFS_DIAGNOSTIC_CODE(0x00831b2f, nfs::audio::MessageBankNodeLists::RemoveWatcherLocked);
NFS_BIND_CODE(0x008314e4, nfs::audio::MessageBankDirectoryLookup::CheckWatchedHandle);
NFS_DIAGNOSTIC_CODE(0x008314e4, nfs::audio::MessageBankDirectoryLookup::CheckWatchedHandle);
NFS_BIND_CODE(0x00831530, nfs::audio::MessageBankRuntime::AllocateNodeWithUnusedWord);
NFS_DIAGNOSTIC_CODE(0x00831530, nfs::audio::MessageBankRuntime::AllocateNodeWithUnusedWord);
