#include "game/runtime/locale/category_text.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {
// Borrow the actual three cdecl arguments: the worker advances the original
// source cell, and cursor/count stores may alias that cell or one another.
__attribute__((naked, noipa)) void LocaleCategoryText::AppendBounded(
    const char*, char**, unsigned*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[append]\n\t"
        "addl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [append] "i"(&LocaleCategoryText::AppendIncoming) : "memory");
}
} // namespace nfs::runtime

NFS_BIND_CODE(0x007e0420, nfs::runtime::LocaleCategoryText::AppendBounded);
NFS_DIAGNOSTIC_CODE(0x007e0420, nfs::runtime::LocaleCategoryText::AppendBounded);
NFS_BIND_CODE(0x007d3b60, nfs::runtime::LocaleCategoryText::Compose);
NFS_DIAGNOSTIC_CODE(0x007d3b60, nfs::runtime::LocaleCategoryText::Compose);
