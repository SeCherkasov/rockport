#include "game/runtime/locale/text_classification.h"
#include "platform/native_stack_guard.h"
#include "platform/native_seh_unwind.h"
#include "core/hook.h"

#define NFS_CLASSIFICATION_RECOVERY_SCOPE_SYMBOL "nfs_classification_recovery_scope"
#define NFS_CLASSIFICATION_STACK_FILTER_SYMBOL "nfs_classification_stack_filter"
#define NFS_CLASSIFICATION_STACK_HANDLER_SYMBOL "nfs_classification_stack_handler"

namespace nfs::runtime {

extern "C" int ClassificationStackFilter() __asm__(NFS_CLASSIFICATION_STACK_FILTER_SYMBOL);
extern "C" void ClassificationStackHandler() __asm__(NFS_CLASSIFICATION_STACK_HANDLER_SYMBOL);

extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    classificationRecoveryScope __asm__(NFS_CLASSIFICATION_RECOVERY_SCOPE_SYMBOL) = {
        0xffffffffu, &ClassificationStackFilter, &ClassificationStackHandler,
    };

// The native __except scope guards the stack allocation and zero-fill. The
// two embedded recovery entries resume with the parent's EBP and inputs.
__attribute__((naked, noipa)) int LocaleTextClassification::Classify(
    unsigned, const char*, int, unsigned short*, unsigned, unsigned, int) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl $-1\n\t"
        "pushl $" NFS_CLASSIFICATION_RECOVERY_SCOPE_SYMBOL "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %%fs:0,%%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%esp,%%fs:0\n\t"
        "subl $0x30,%%esp\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-76\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-80\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-84\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "leal -0x40(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[prepare]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%edx,%%edx\n\t"
        "jz .LClassifyDone_%=\n\t"
        "movl $0,-4(%%ebp)\n\t"
        "movl -0x34(%%ebp),%%eax\n\t"
        "shll $1,%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x40(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x40(%%ebp),%%eax\n\t"
        "movl %%eax,-0x3c(%%ebp)\n\t"
        "leal -0x40(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[zero]\n\t"
        "addl $4,%%esp\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LClassifyFinish_%=\n\t"
        ".globl " NFS_CLASSIFICATION_STACK_FILTER_SYMBOL "\n"
        NFS_CLASSIFICATION_STACK_FILTER_SYMBOL ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_CLASSIFICATION_STACK_HANDLER_SYMBOL "\n"
        NFS_CLASSIFICATION_STACK_HANDLER_SYMBOL ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x3c(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LClassifyFinish_%=:\n\t"
        "leal -0x40(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[finish]\n\t"
        "addl $4,%%esp\n\t"
        ".LClassifyDone_%=:\n\t"
        "leal -0x4c(%%ebp),%%esp\n\t"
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
        : : [prepare] "i"(&LocaleTextClassification::Prepare),
            [zero] "i"(&LocaleTextClassification::ZeroWide),
            [finish] "i"(&LocaleTextClassification::FinishWide) : "memory");
}
} // namespace nfs::runtime
NFS_DIAGNOSTIC_CODE(0x007e2560, nfs::runtime::LocaleTextClassification::Classify);
