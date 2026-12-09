#include "game/runtime/signal_actions_detail.h"
#include "core/hook.h"

namespace nfs::runtime {

// The native callbacks can observe and change these original argument cells.
// Keep the public cdecl packet alive while ordinary C++ stages borrow it.
// Reserve the native parent-word positions before placing the outgoing packet.
// MOV captures give C++ defined carried bits without a new fallback policy.
__attribute__((naked, noipa)) unsigned SignalActions::Install(int, unsigned) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5, -8\n\t"
        "mov %%esp, %%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "sub $0x38, %%esp\n\t"
        "and $-16, %%esp\n\t"
        "sub $16, %%esp\n\t"
        "mov -0x1c(%%ebp), %%eax\n\t"
        "mov %%eax, 4(%%esp)\n\t"
        "lea 8(%%ebp), %%eax\n\t"
        "mov %%eax, (%%esp)\n\t"
        "call %c[body]\n\t"
        "mov %%ebp, %%esp\n\t"
        "pop %%ebp\n\t"
        ".cfi_def_cfa 4, 4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : [body] "i" (&signal_detail::InstallIncoming) : "memory");
}

__attribute__((naked, noipa)) int SignalActions::Raise(int) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5, -8\n\t"
        "mov %%esp, %%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "sub $0x38, %%esp\n\t"
        "and $-16, %%esp\n\t"
        "sub $16, %%esp\n\t"
        "mov -0x20(%%ebp), %%eax\n\t"
        "mov %%eax, 4(%%esp)\n\t"
        "mov -0x24(%%ebp), %%eax\n\t"
        "mov %%eax, 8(%%esp)\n\t"
        "mov -0x34(%%ebp), %%eax\n\t"
        "mov %%eax, 12(%%esp)\n\t"
        "lea 8(%%ebp), %%eax\n\t"
        "mov %%eax, (%%esp)\n\t"
        "call %c[body]\n\t"
        "mov %%ebp, %%esp\n\t"
        "pop %%ebp\n\t"
        ".cfi_def_cfa 4, 4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : [body] "i" (&signal_detail::RaiseIncoming) : "memory");
}

}  // namespace nfs::runtime

NFS_BIND_CODE(0x007dcbb0, nfs::runtime::SignalActions::Install);
NFS_DIAGNOSTIC_CODE(0x007dcbb0, nfs::runtime::SignalActions::Install);
NFS_BIND_CODE(0x007dcef0, nfs::runtime::SignalActions::Raise);
NFS_DIAGNOSTIC_CODE(0x007dcef0, nfs::runtime::SignalActions::Raise);
NFS_BIND_CODE(0x007dd150, nfs::runtime::SignalActions::Find);
NFS_DIAGNOSTIC_CODE(0x007dd150, nfs::runtime::SignalActions::Find);
