#include "game/runtime/locale/locale_name.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
namespace nfs::runtime {
// Expansion owns the original record/padding/cookie frame and incoming arguments.
__attribute__((naked, noipa)) const char* LocaleName::Expand(const char*, char*, void*, void*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "subl $0x9c,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-4(%%ebp)\n\t"
        "leal -0x9c(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "call %P[body]\n\taddl $8,%%esp\n\t"
        "movl -4(%%ebp),%%ecx\n\tcall %P[guard]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&LocaleName::ExpandIncoming),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
// Only the native fronts borrow the physical by-value packet. Helpers use C++.
__attribute__((naked, noipa)) int LocaleName::Parse(LocaleNameRecord*, const char*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\taddl $4,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&LocaleName::ParseIncoming) : "memory");
}
__attribute__((naked, noipa)) void LocaleName::Compose(char*, const LocaleNameRecord*) {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "leal 8(%%ebp),%%eax\n\tpushl %%eax\n\tcall %P[body]\n\taddl $4,%%esp\n\t"
        "popl %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&LocaleName::ComposeIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007d3c70, nfs::runtime::LocaleName::Expand);
NFS_DIAGNOSTIC_CODE(0x007d3c70, nfs::runtime::LocaleName::Expand);
NFS_BIND_CODE(0x007d3eb0, nfs::runtime::LocaleName::Parse);
NFS_DIAGNOSTIC_CODE(0x007d3eb0, nfs::runtime::LocaleName::Parse);
NFS_BIND_CODE(0x007d4020, nfs::runtime::LocaleName::Compose);
NFS_DIAGNOSTIC_CODE(0x007d4020, nfs::runtime::LocaleName::Compose);
