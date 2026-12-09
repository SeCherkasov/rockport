#include "game/runtime/message_dialog.h"
#include "core/hook.h"

namespace nfs::runtime {

// Library/window callbacks precede the native reads of all three arguments.
__attribute__((naked, noipa)) int RuntimeMessageDialog::Show(
    const char*, const char*, unsigned) {
    asm volatile(
        "push %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5, -8\n\t"
        "mov %%esp, %%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "and $-16, %%esp\n\t"
        "sub $12, %%esp\n\t"
        "lea 8(%%ebp), %%eax\n\t"
        "push %%eax\n\t"
        "call %c[body]\n\t"
        "mov %%ebp, %%esp\n\t"
        "pop %%ebp\n\t"
        ".cfi_def_cfa 4, 4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : [body] "i" (&ShowIncoming) : "memory");
}

}  // namespace nfs::runtime

NFS_BIND_CODE(0x007de140, nfs::runtime::RuntimeMessageDialog::Show);
NFS_DIAGNOSTIC_CODE(0x007de140, nfs::runtime::RuntimeMessageDialog::Show);
