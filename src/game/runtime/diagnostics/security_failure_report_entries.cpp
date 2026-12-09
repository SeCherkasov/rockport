#include "game/runtime/diagnostics/security_failure_report.h"
#include "game/runtime/security_cookie_storage.h"
#include "platform/imports.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "platform/native_stack_guard.h"
#include "game/runtime/process_shutdown.h"
#include "platform/native_seh_unwind.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::runtime {

#define NFS_SECURITY_FAILURE_SCOPE "nfs_security_failure_scope"
#define NFS_SECURITY_FAILURE_FILTER "nfs_security_failure_filter"
#define NFS_SECURITY_FAILURE_ACTION "nfs_security_failure_action"

extern "C" int security_failure_filter() __asm__(NFS_SECURITY_FAILURE_FILTER);
extern "C" void security_failure_action() __asm__(NFS_SECURITY_FAILURE_ACTION);
extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    security_failure_scope __asm__(NFS_SECURITY_FAILURE_SCOPE) = {
        0xffffffffu, &security_failure_filter, &security_failure_action,
    };

#define NFS_SECURITY_CALLBACK_SCOPE "nfs_security_callback_scope"
#define NFS_SECURITY_CALLBACK_FILTER "nfs_security_callback_filter"
#define NFS_SECURITY_CALLBACK_ACTION "nfs_security_callback_action"

extern "C" int security_callback_filter() __asm__(NFS_SECURITY_CALLBACK_FILTER);
extern "C" void security_callback_action() __asm__(NFS_SECURITY_CALLBACK_ACTION);
extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    security_callback_scope __asm__(NFS_SECURITY_CALLBACK_SCOPE) = {
        0xffffffffu, &security_callback_filter, &security_callback_action,
    };

// Only the physical EH3 frame, original argument homes, dynamic stack probe,
// saved-ESP funclets and opaque EAX-preserving exit/GS tail remain assembly.
__attribute__((naked, noipa))
unsigned SecurityFailureReport::Report(int, void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push $-1\n\tpush $" NFS_SECURITY_CALLBACK_SCOPE "\n\t"
        "push $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\tmov %%esp,%%fs:0\n\t"
        "sub $0x134,%%esp\n\t"
        "mov " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\tmov %%eax,-0x2c(%%ebp)\n\t"
        "push %%ebx\n\t.cfi_offset 3,-336\n\t"
        "push %%esi\n\t.cfi_offset 6,-340\n\t"
        "push %%edi\n\t.cfi_offset 7,-344\n\t"
        "mov %%esp,-0x18(%%ebp)\n\t"
        "and $-16,%%esp\n\tcall %P[hasHandler]\n\t"
        "lea -0x150(%%ebp),%%esp\n\ttest %%eax,%%eax\n\tje 2f\n\t"
        "movl $0,-4(%%ebp)\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[invoke]\n\t"
        "lea -0x150(%%ebp),%%esp\n\tmovl $-1,-4(%%ebp)\n\tjmp 3f\n\t"
        ".globl " NFS_SECURITY_CALLBACK_FILTER "\n"
        NFS_SECURITY_CALLBACK_FILTER ":\n\t"
        "mov $1,%%eax\n\tret\n\t"
        ".globl " NFS_SECURITY_CALLBACK_ACTION "\n"
        NFS_SECURITY_CALLBACK_ACTION ":\n\t"
        "mov -0x18(%%ebp),%%esp\n\tmovl $-1,-4(%%ebp)\n\tjmp 3f\n\t"
        "2:\n\tand $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea -0x144(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[prepare]\n\t"
        "lea -0x150(%%ebp),%%esp\n\tcall " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "mov %%esp,-0x144(%%ebp)\n\tmov %%esp,-0x18(%%ebp)\n\t"
        "mov -0x144(%%ebp),%%eax\n\tmov %%eax,-0x24(%%ebp)\n\t"
        "mov %%esp,%%ebx\n\t"
        "and $-16,%%esp\n\tsub $12,%%esp\n\t"
        "lea -0x144(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[show]\n\t"
        "mov %%ebx,%%esp\n\t"
        "3:\n\tpush $3\n\tcall %P[exit]\n\t"
        "lea -0x150(%%ebp),%%esp\n\t"
        "mov -0x10(%%ebp),%%ecx\n\tmov %%ecx,%%fs:0\n\t"
        "mov -0x2c(%%ebp),%%ecx\n\tcall " NFS_CHECK_NATIVE_STACK_COOKIE_SYMBOL "\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [hasHandler] "i"(&HasUserHandler),
            [invoke] "i"(&InvokeUserHandlerIncoming),
            [prepare] "i"(&PrepareDialogIncoming), [show] "i"(&ShowDialog),
            [exit] "i"(&ProcessShutdown::ExitWithoutRegisteredCallbacks) : "memory");
}

__attribute__((naked, noipa)) unsigned SecurityFailureReport::ReportOverrun() {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push $-1\n\tpush $" NFS_SECURITY_FAILURE_SCOPE "\n\t"
        "push $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\tmov %%esp,%%fs:0\n\t"
        "sub $8,%%esp\n\tpush %%ebx\n\t.cfi_offset 3,-36\n\t"
        "push %%esi\n\t.cfi_offset 6,-40\n\tpush %%edi\n\t.cfi_offset 7,-44\n\t"
        "mov %%esp,-0x18(%%ebp)\n\tmovl $0,-4(%%ebp)\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush $0\n\tpush $1\n\tcall %P[report]\n\t"
        "lea -0x24(%%ebp),%%esp\n\tmovl $-1,-4(%%ebp)\n\tjmp 1f\n\t"
        ".globl " NFS_SECURITY_FAILURE_FILTER "\n"
        NFS_SECURITY_FAILURE_FILTER ":\n\t"
        "mov $1,%%eax\n\tret\n\t"
        ".globl " NFS_SECURITY_FAILURE_ACTION "\n"
        NFS_SECURITY_FAILURE_ACTION ":\n\t"
        "mov -0x18(%%ebp),%%esp\n\tmovl $-1,-4(%%ebp)\n\t"
        "1:\n\tpush $3\n\tcall *" NFS_ASM_IMPORT(ExitProcess) "\n\t"
        "mov -0x10(%%ebp),%%ecx\n\tmov %%ecx,%%fs:0\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [report] "i"(&Report) : "memory");
}

__attribute__((naked, noipa)) unsigned SecurityFailureReport::ReportUnknownFailure() {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush $0\n\tpush $1\n\tcall %P[report]\n\t"
        "mov %%ebp,%%esp\n\tpop %%ebp\n\t.cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [report] "i"(&Report) : "memory");
}
}  // namespace nfs::runtime

NFS_BIND_CODE(0x007e3cf0, nfs::runtime::SecurityFailureReport::Report);
NFS_DIAGNOSTIC_CODE(0x007e3cf0, nfs::runtime::SecurityFailureReport::Report);
NFS_BIND_CODE(0x007d6cc0, nfs::runtime::SecurityFailureReport::ReportOverrun);
NFS_DIAGNOSTIC_CODE(0x007d6cc0, nfs::runtime::SecurityFailureReport::ReportOverrun);
NFS_BIND_CODE(0x007e3f40, nfs::runtime::SecurityFailureReport::ReportUnknownFailure);
NFS_DIAGNOSTIC_CODE(0x007e3f40, nfs::runtime::SecurityFailureReport::ReportUnknownFailure);
