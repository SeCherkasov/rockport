#include "game/runtime/security_cookie.h"
#include "game/runtime/security_cookie_storage.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {
// The two native cookie reads precede any EAX write. Keep their early return
// and the original four uninitialized output words at EBP-8/-4/-18/-14.
__attribute__((naked, noipa)) unsigned SecurityCookie::Initialize() {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\tsub $0x1c,%%esp\n\t"
        "cmpl $0," NFS_ASM_SECURITY_COOKIE_WORD "\n\tje 1f\n\t"
        "cmpl $0xbb40e64e," NFS_ASM_SECURITY_COOKIE_WORD "\n\tjne 2f\n\t"
        "1:\n\tand $-16,%%esp\n\tsub $12,%%esp\n\t"
        "push -0x14(%%ebp)\n\tpush -0x18(%%ebp)\n\t"
        "push -4(%%ebp)\n\tpush -8(%%ebp)\n\t"
        "lea -0x1c(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[body]\n\t"
        "2:\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&InitializeIncoming) : "memory");
}
}  // namespace nfs::runtime

NFS_BIND_CODE(0x007e3c50, nfs::runtime::SecurityCookie::Initialize);
NFS_DIAGNOSTIC_CODE(0x007e3c50, nfs::runtime::SecurityCookie::Initialize);
