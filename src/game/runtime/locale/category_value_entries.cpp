#include "game/runtime/locale/category_value.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"

namespace nfs::runtime {
// Native7E63D0: cdecl4, true caller cells, AC-byte scratch and cookie at EBP-C.
// Only this entry owns the frame; allocation/query/conversion stages use C++.
__attribute__((naked, noipa)) int LocaleCategoryValue::Read(
    int, unsigned long, unsigned long, void*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "subl $0xac,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-0xc(%%ebp)\n\t"
        "leal 8(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "leal -0xac(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[body]\n\t"
        "addl $8,%%esp\n\t"
        "movl -0xc(%%ebp),%%ecx\n\t"
        "call %P[guard]\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret"
        : : [body] "i"(&LocaleCategoryValue::ReadIncoming),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
} // namespace nfs::runtime

NFS_BIND_CODE(0x007e63d0, nfs::runtime::LocaleCategoryValue::Read);
NFS_DIAGNOSTIC_CODE(0x007e63d0, nfs::runtime::LocaleCategoryValue::Read);
