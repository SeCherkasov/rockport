#include "game/runtime/locale/locale_information.h"
#include "platform/native_stack_guard.h"
#include "platform/native_seh_unwind.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {

#define NFS_WIDE_LOCALE_STACK_SCOPE "nfs_wide_locale_stack_scope"
#define NFS_WIDE_LOCALE_STACK_FILTER "nfs_wide_locale_stack_filter"
#define NFS_WIDE_LOCALE_STACK_ACTION "nfs_wide_locale_stack_action"

extern "C" int wide_locale_stack_filter() __asm__(NFS_WIDE_LOCALE_STACK_FILTER);
extern "C" void wide_locale_stack_action() __asm__(NFS_WIDE_LOCALE_STACK_ACTION);
extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    wide_locale_stack_scope __asm__(NFS_WIDE_LOCALE_STACK_SCOPE) = {
        0xffffffffu, &wide_locale_stack_filter, &wide_locale_stack_action,
    };

#define NFS_NARROW_LOCALE_STACK_SCOPE "nfs_narrow_locale_stack_scope"
#define NFS_NARROW_LOCALE_STACK_FILTER "nfs_narrow_locale_stack_filter"
#define NFS_NARROW_LOCALE_STACK_ACTION "nfs_narrow_locale_stack_action"

extern "C" int narrow_locale_stack_filter() __asm__(NFS_NARROW_LOCALE_STACK_FILTER);
extern "C" void narrow_locale_stack_action() __asm__(NFS_NARROW_LOCALE_STACK_ACTION);
extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    narrow_locale_stack_scope __asm__(NFS_NARROW_LOCALE_STACK_SCOPE) = {
        0xffffffffu, &narrow_locale_stack_filter, &narrow_locale_stack_action,
    };

// Only the native recovery scope and stack-probe operation remain here.
// Its handler resumes with the parent EBP and the original argument cells.
__attribute__((naked, noipa)) int LocaleInformation::Wide(unsigned, unsigned, unsigned short*, int, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl $-1\n\t"
        "pushl $" NFS_WIDE_LOCALE_STACK_SCOPE "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %%fs:0,%%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%esp,%%fs:0\n\t"
        "subl $0x1c,%%esp\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-56\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-60\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-64\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "leal -0x2c(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[prepare]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%edx,%%edx\n\t"
        "jz .LWideDone_%=\n\t"
        "movl $0,-4(%%ebp)\n\t"
        "movl -0x20(%%ebp),%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x2c(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x2c(%%ebp),%%ecx\n\t"
        "movl %%ecx,-0x28(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LWideConvert_%=\n\t"
        ".globl " NFS_WIDE_LOCALE_STACK_FILTER "\n"
        NFS_WIDE_LOCALE_STACK_FILTER ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_WIDE_LOCALE_STACK_ACTION "\n"
        NFS_WIDE_LOCALE_STACK_ACTION ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x28(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LWideConvert_%=:\n\t"
        "leal -0x2c(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[convert]\n\t"
        "addl $4,%%esp\n\t"
        ".LWideDone_%=:\n\t"
        "leal -0x38(%%ebp),%%esp\n\t"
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
        : : [prepare] "i"(&LocaleInformation::PrepareWide),
            [convert] "i"(&LocaleInformation::ConvertWide) : "memory");
}
__attribute__((naked, noipa)) int LocaleInformation::Narrow(unsigned, unsigned, char*, int, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl $-1\n\t"
        "pushl $" NFS_NARROW_LOCALE_STACK_SCOPE "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %%fs:0,%%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%esp,%%fs:0\n\t"
        "subl $0x1c,%%esp\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-56\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-60\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-64\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "leal -0x2c(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[prepare]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%edx,%%edx\n\t"
        "jz .LNarrowDone_%=\n\t"
        "movl $0,-4(%%ebp)\n\t"
        "movl -0x20(%%ebp),%%eax\n\t"
        "shll $1,%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x2c(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x2c(%%ebp),%%ecx\n\t"
        "movl %%ecx,-0x28(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LNarrowConvert_%=\n\t"
        ".globl " NFS_NARROW_LOCALE_STACK_FILTER "\n"
        NFS_NARROW_LOCALE_STACK_FILTER ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_NARROW_LOCALE_STACK_ACTION "\n"
        NFS_NARROW_LOCALE_STACK_ACTION ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x28(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LNarrowConvert_%=:\n\t"
        "leal -0x2c(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[convert]\n\t"
        "addl $4,%%esp\n\t"
        ".LNarrowDone_%=:\n\t"
        "leal -0x38(%%ebp),%%esp\n\t"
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
        : : [prepare] "i"(&LocaleInformation::PrepareNarrow),
            [convert] "i"(&LocaleInformation::ConvertNarrow) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007e7090, nfs::runtime::LocaleInformation::Wide);
NFS_DIAGNOSTIC_CODE(0x007e7090, nfs::runtime::LocaleInformation::Wide);
NFS_BIND_CODE(0x007e7270, nfs::runtime::LocaleInformation::Narrow);
NFS_DIAGNOSTIC_CODE(0x007e7270, nfs::runtime::LocaleInformation::Narrow);
