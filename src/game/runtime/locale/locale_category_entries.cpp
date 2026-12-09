#include "game/runtime/locale/locale_category.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
// Retain the native scratch/cookie offsets and borrow the true incoming pair.
// Algorithms, cache promotion and rollback are ordinary C++ owner methods.
__attribute__((naked, noipa)) char* LocaleCategory::Apply(int, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "subl $0x1cc,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-4(%%ebp)\n\t"
        "leal -0x1cc(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "call %P[body]\n\taddl $8,%%esp\n\t"
        "movl -4(%%ebp),%%ecx\n\tcall %P[guard]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&LocaleCategory::ApplyIncoming),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007d3790, nfs::runtime::LocaleCategory::Apply);
NFS_DIAGNOSTIC_CODE(0x007d3790, nfs::runtime::LocaleCategory::Apply);
