#include "game/runtime/locale/locale_request.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
// The native 0x88-byte unchecked name buffer ends at its saved cookie. Keep
// that physical boundary and the original arguments, without replaying the
// request algorithms or introducing another cookie/security policy.
__attribute__((naked, noipa)) char* LocaleRequest::ApplyLocked(int, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "subl $0xb4,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-8(%%ebp)\n\t"
        "leal -0x90(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "call %P[body]\n\taddl $8,%%esp\n\t"
        "movl -8(%%ebp),%%ecx\n\tcall %P[guard]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&LocaleRequest::Dispatch),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007d33e0, nfs::runtime::LocaleRequest::ApplyLocked);
NFS_DIAGNOSTIC_CODE(0x007d33e0, nfs::runtime::LocaleRequest::ApplyLocked);
