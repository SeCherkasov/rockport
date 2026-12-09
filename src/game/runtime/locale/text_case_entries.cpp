#include "game/runtime/locale/text_case.h"
#include "platform/native_stack_guard.h"
#include "platform/native_seh_unwind.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {

#define NFS_LOWERCASE_STACK_SCOPE "nfs_lowercase_stack_scope"
#define NFS_LOWERCASE_STACK_FILTER "nfs_lowercase_stack_filter"
#define NFS_LOWERCASE_STACK_ACTION "nfs_lowercase_stack_action"

extern "C" int lowercase_stack_filter() __asm__(NFS_LOWERCASE_STACK_FILTER);
extern "C" void lowercase_stack_action() __asm__(NFS_LOWERCASE_STACK_ACTION);
extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    lowercase_stack_scope __asm__(NFS_LOWERCASE_STACK_SCOPE) = {
        0xffffffffu, &lowercase_stack_filter, &lowercase_stack_action,
    };

// The original argument cell and dynamic stack recovery require this front;
// locale selection, mapping and buffer ownership remain ordinary C++.
__attribute__((naked, noipa)) char* LocaleTextCase::Lowercase(char*) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl $-1\n\t"
        "pushl $" NFS_LOWERCASE_STACK_SCOPE "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %%fs:0,%%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%esp,%%fs:0\n\t"
        "subl $0x20,%%esp\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-60\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-64\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-68\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "leal -0x30(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[prepare]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%edx,%%edx\n\t"
        "jz .LCaseDone_%=\n\t"
        "movl $0,-4(%%ebp)\n\t"
        "movl -0x24(%%ebp),%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x30(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x30(%%ebp),%%ecx\n\t"
        "movl %%ecx,-0x20(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LCaseFinish_%=\n\t"
        ".globl " NFS_LOWERCASE_STACK_FILTER "\n"
        NFS_LOWERCASE_STACK_FILTER ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_LOWERCASE_STACK_ACTION "\n"
        NFS_LOWERCASE_STACK_ACTION ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x20(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LCaseFinish_%=:\n\t"
        "leal -0x30(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[finish]\n\t"
        "addl $4,%%esp\n\t"
        ".LCaseDone_%=:\n\t"
        "leal -0x3c(%%ebp),%%esp\n\t"
        "movl -0x10(%%ebp),%%ecx\n\t"
        "movl %%ecx,%%fs:0\n\t"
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
        : : [prepare] "i"(&LocaleTextCase::Prepare),
            [finish] "i"(&LocaleTextCase::Finish) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x00867210, nfs::runtime::LocaleTextCase::Lowercase);
NFS_DIAGNOSTIC_CODE(0x00867210, nfs::runtime::LocaleTextCase::Lowercase);
