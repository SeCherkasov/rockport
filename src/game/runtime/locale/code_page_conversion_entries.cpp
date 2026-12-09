#include "game/runtime/locale/code_page_conversion.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "platform/native_stack_guard.h"
#include "platform/native_seh_unwind.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {

#define NFS_CODE_PAGE_STACK_SCOPE "nfs_code_page_stack_scope"
#define NFS_CODE_PAGE_STACK_FILTER "nfs_code_page_stack_filter"
#define NFS_CODE_PAGE_STACK_ACTION "nfs_code_page_stack_action"

extern "C" int code_page_stack_filter() __asm__(NFS_CODE_PAGE_STACK_FILTER);
extern "C" void code_page_stack_action() __asm__(NFS_CODE_PAGE_STACK_ACTION);
extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    code_page_stack_scope __asm__(NFS_CODE_PAGE_STACK_SCOPE) = {
        0xffffffffu, &code_page_stack_filter, &code_page_stack_action,
    };

// Only dynamic stack recovery, the original argument cells and the cookie
// boundary require this frame. Conversion and ownership stages are C++.
__attribute__((naked, noipa)) char* CodePageConversion::Convert(
    unsigned, unsigned, const char*, int*, char*, int) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl $-1\n\t"
        "pushl $" NFS_CODE_PAGE_STACK_SCOPE "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %%fs:0,%%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%esp,%%fs:0\n\t"
        "subl $0x3c,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-0x34(%%ebp)\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-88\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-92\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-96\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "leal -0x4c(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[prepare]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%edx,%%edx\n\t"
        "jz .LConversionDone_%=\n\t"
        "movl $0,-4(%%ebp)\n\t"
        "movl -0x28(%%ebp),%%eax\n\t"
        "shll $1,%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x4c(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x4c(%%ebp),%%eax\n\t"
        "movl %%eax,-0x30(%%ebp)\n\t"
        "leal -0x4c(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[zero]\n\t"
        "addl $4,%%esp\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LConversionFinish_%=\n\t"
        ".globl " NFS_CODE_PAGE_STACK_FILTER "\n"
        NFS_CODE_PAGE_STACK_FILTER ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_CODE_PAGE_STACK_ACTION "\n"
        NFS_CODE_PAGE_STACK_ACTION ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x30(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LConversionFinish_%=:\n\t"
        "leal -0x4c(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[finish]\n\t"
        "addl $4,%%esp\n\t"
        ".LConversionDone_%=:\n\t"
        "leal -0x58(%%ebp),%%esp\n\t"
        "movl -0x10(%%ebp),%%ecx\n\t"
        "movl %%ecx,%%fs:0\n\t"
        "movl -0x34(%%ebp),%%ecx\n\t"
        "call " NFS_CHECK_NATIVE_STACK_COOKIE_SYMBOL "\n\t"
        "popl %%edi\n\t"
        ".cfi_restore 7\n\t"
        "popl %%esi\n\t"
        ".cfi_restore 6\n\t"
        "popl %%ebx\n\t"
        ".cfi_restore 3\n\t"
        "movl %%ebp,%%esp\n\t"
        "popl %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t"
        ".cfi_restore 5\n\t"
        "ret\n\t"
        : : [prepare] "i"(&CodePageConversion::Prepare),
            [zero] "i"(&CodePageConversion::ZeroWide),
            [finish] "i"(&CodePageConversion::Finish) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007e37e0, nfs::runtime::CodePageConversion::Convert);
NFS_DIAGNOSTIC_CODE(0x007e37e0, nfs::runtime::CodePageConversion::Convert);
