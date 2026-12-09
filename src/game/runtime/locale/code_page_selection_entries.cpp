#include "game/runtime/locale/code_page_selection.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {
// The locale query exposes the native seven-byte buffer beside its raw cookie.
__attribute__((naked, noipa)) int CodePageSelection::DefaultForLocale(unsigned long) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $0x10,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-8(%%ebp)\n\t"
        "pushl 8(%%ebp)\n\t"
        "leal -0x10(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t"
        "movl %%eax,-4(%%ebp)\n\t"
        "movl -4(%%ebp),%%eax\n\t"
        "movl -8(%%ebp),%%ecx\n\t"
        "call %P[guard]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        : : [body] "i"(&CodePageSelection::ReadDefault),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
} // namespace nfs::runtime


NFS_BIND_CODE(0x007dd470, nfs::runtime::CodePageSelection::Resolve);
NFS_DIAGNOSTIC_CODE(0x007dd470, nfs::runtime::CodePageSelection::Resolve);
NFS_BIND_CODE(0x007dd7c0, nfs::runtime::CodePageSelection::Language);
NFS_DIAGNOSTIC_CODE(0x007dd7c0, nfs::runtime::CodePageSelection::Language);

NFS_BIND_CODE(0x007e3780, nfs::runtime::CodePageSelection::DefaultForLocale);
NFS_DIAGNOSTIC_CODE(0x007e3780, nfs::runtime::CodePageSelection::DefaultForLocale);
