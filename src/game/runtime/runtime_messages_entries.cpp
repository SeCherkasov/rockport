#include "game/runtime/runtime_messages.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"
namespace nfs::runtime {
// Own the exposed native buffer/cookie frame and borrow the original number.
__attribute__((naked, noipa)) void RuntimeMessages::Write(int) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $0x124,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-0x14(%%ebp)\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-304\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "leal -0x124(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t"
        "leal -0x128(%%ebp),%%esp\n\t"
        "movl -0x14(%%ebp),%%ecx\n\t"
        "call %P[guard]\n\t"
        "popl %%esi\n\t"
        ".cfi_restore 6\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        : : [body] "i"(&RuntimeMessages::WriteIncoming),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007cd6f0, nfs::runtime::RuntimeMessages::Banner);
NFS_DIAGNOSTIC_CODE(0x007cd6f0, nfs::runtime::RuntimeMessages::Banner);
NFS_BIND_CODE(0x007cd740, nfs::runtime::RuntimeMessages::Write);
NFS_DIAGNOSTIC_CODE(0x007cd740, nfs::runtime::RuntimeMessages::Write);
