#include "game/runtime/locale/character_category.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::runtime {
// Keep the native GetCPInfo destination EBP-24 and cookie EBP-10 boundary.
// The allocation/classification/publication stages run in ordinary C++.
__attribute__((naked, noipa)) int LocaleCharacterCategory::Install() {
    asm volatile(
        "pushl %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "subl $0x2c,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-0x10(%%ebp)\n\t"
        "leal -0x24(%%ebp),%%eax\n\tpushl %%eax\n\t"
        "call %P[body]\n\taddl $4,%%esp\n\t"
        "movl -0x10(%%ebp),%%ecx\n\tcall %P[guard]\n\t"
        "movl %%ebp,%%esp\n\tpopl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [body] "i"(&LocaleCharacterCategory::Build),
            [guard] "i"(&::nfs::runtime::StackCookie::CheckNative) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007e20f0, nfs::runtime::LocaleCharacterCategory::Install);
NFS_DIAGNOSTIC_CODE(0x007e20f0, nfs::runtime::LocaleCharacterCategory::Install);
