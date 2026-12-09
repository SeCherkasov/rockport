#include "game/audio/banks/message_bank_node_lists.h"
#include "core/hook.h"

namespace nfs::audio {
__attribute__((naked, noipa)) int MessageBankNodeLists::PushSecondaryHandle(void*, void*) {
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
            "i"(static_cast<unsigned>(CheckedOperation::PushSecondary)) : "memory");
}
} // namespace nfs::audio
NFS_BIND_CODE(0x008317bc, nfs::audio::MessageBankNodeLists::PushSecondaryHandle);
NFS_DIAGNOSTIC_CODE(0x008317bc, nfs::audio::MessageBankNodeLists::PushSecondaryHandle);
