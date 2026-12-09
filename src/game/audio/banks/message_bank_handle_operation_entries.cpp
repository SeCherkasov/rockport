#include "game/audio/banks/message_bank_node_lists.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankNodeLists::PushHandle(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $%c1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push (%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::CheckedIncoming),
            "i"(static_cast<unsigned>(CheckedOperation::Push)) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::RemoveHandle(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $%c1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push (%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::CheckedIncoming),
            "i"(static_cast<unsigned>(CheckedOperation::Remove)) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::RemoveAlternateHandle(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $%c1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push (%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::CheckedIncoming),
            "i"(static_cast<unsigned>(CheckedOperation::RemoveAlternate)) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::SetWatched(void*, const unsigned*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push (%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::SetWatchedIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::AddWatcher(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push (%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $8, %%esp\n\t"
        ".cfi_adjust_cfa_offset -8\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::AddWatcherIncoming) : "memory");
}
__attribute__((naked, noipa)) int MessageBankNodeLists::RemoveWatcher(void*, void*) {
    asm volatile(
        "lea 4(%%esp), %%eax\n\t"
        "push $%c1\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "push (%%eax)\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %c0\n\t"
        "add $12, %%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\t"
        "ret\n\t"
        : : "i"(&MessageBankNodeLists::CheckedIncoming),
            "i"(static_cast<unsigned>(CheckedOperation::RemoveWatcher)) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008316d0, nfs::audio::MessageBankNodeLists::PushHandle);
NFS_DIAGNOSTIC_CODE(0x008316d0, nfs::audio::MessageBankNodeLists::PushHandle);
NFS_BIND_CODE(0x008316f2, nfs::audio::MessageBankNodeLists::RemoveHandle);
NFS_DIAGNOSTIC_CODE(0x008316f2, nfs::audio::MessageBankNodeLists::RemoveHandle);
NFS_BIND_CODE(0x008317de, nfs::audio::MessageBankNodeLists::RemoveAlternateHandle);
NFS_DIAGNOSTIC_CODE(0x008317de, nfs::audio::MessageBankNodeLists::RemoveAlternateHandle);
NFS_BIND_CODE(0x00831880, nfs::audio::MessageBankNodeLists::SetWatched);
NFS_DIAGNOSTIC_CODE(0x00831880, nfs::audio::MessageBankNodeLists::SetWatched);
NFS_BIND_CODE(0x008318c7, nfs::audio::MessageBankNodeLists::AddWatcher);
NFS_DIAGNOSTIC_CODE(0x008318c7, nfs::audio::MessageBankNodeLists::AddWatcher);
NFS_BIND_CODE(0x008318fa, nfs::audio::MessageBankNodeLists::RemoveWatcher);
NFS_DIAGNOSTIC_CODE(0x008318fa, nfs::audio::MessageBankNodeLists::RemoveWatcher);
