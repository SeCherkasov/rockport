#include "game/runtime/locale/collation.h"
#include "game/runtime/security_cookie_storage.h"
#include "game/runtime/diagnostics/stack_cookie.h"
#include "platform/native_stack_guard.h"
#include "platform/native_seh_unwind.h"
#include "core/hook.h"
#include "core/original.h"

#define NFS_LOCALE_COLLATION_STACK_SCOPE_SYMBOL "nfs_locale_collation_stack_scope"
#define NFS_LOCALE_COLLATION_LEFT_STACK_FILTER_SYMBOL "nfs_locale_collation_left_stack_filter"
#define NFS_LOCALE_COLLATION_LEFT_STACK_HANDLER_SYMBOL "nfs_locale_collation_left_stack_handler"
#define NFS_LOCALE_COLLATION_RIGHT_STACK_FILTER_SYMBOL "nfs_locale_collation_right_stack_filter"
#define NFS_LOCALE_COLLATION_RIGHT_STACK_HANDLER_SYMBOL "nfs_locale_collation_right_stack_handler"

namespace nfs::runtime {

extern "C" int LocaleCollationLeftStackFilter() __asm__(NFS_LOCALE_COLLATION_LEFT_STACK_FILTER_SYMBOL);
extern "C" void LocaleCollationLeftStackHandler() __asm__(NFS_LOCALE_COLLATION_LEFT_STACK_HANDLER_SYMBOL);
extern "C" int LocaleCollationRightStackFilter() __asm__(NFS_LOCALE_COLLATION_RIGHT_STACK_FILTER_SYMBOL);
extern "C" void LocaleCollationRightStackHandler() __asm__(NFS_LOCALE_COLLATION_RIGHT_STACK_HANDLER_SYMBOL);

extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    localeCollationStackScope[2] __asm__(NFS_LOCALE_COLLATION_STACK_SCOPE_SYMBOL) = {
        {0xffffffffu, &LocaleCollationLeftStackFilter, &LocaleCollationLeftStackHandler},
        {0xffffffffu, &LocaleCollationRightStackFilter, &LocaleCollationRightStackHandler},
    };

__attribute__((naked, noipa)) int LocaleCollation::Collate(const char*, const char*) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[incoming]\n\t"
        "addl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret\n\t"
        : : [incoming] "i"(&LocaleCollation::CollateIncoming) : "memory");
}

// The two native stack probes have distinct recoverable SEH states. C++ owns
// comparison and explicit cleanup; this seam owns their real frame and cookie.
__attribute__((naked, noipa)) int LocaleCollation::Compare(
    unsigned, unsigned, const char*, int, const char*, int, unsigned) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl $-1\n\t"
        "pushl $" NFS_LOCALE_COLLATION_STACK_SCOPE_SYMBOL "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %%fs:0,%%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%esp,%%fs:0\n\t"
        "subl $0x58,%%esp\n\t"
        "movl " NFS_ASM_SECURITY_COOKIE_WORD ",%%eax\n\t"
        "movl %%eax,-0x4c(%%ebp)\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-116\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-120\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-124\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "leal -0x68(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[prepare]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%edx,%%edx\n\t"
        "jz .LCollationDone_%=\n\t"
        "movl $0,-4(%%ebp)\n\t"
        "movl -0x30(%%ebp),%%eax\n\t"
        "shll $1,%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x64(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x64(%%ebp),%%eax\n\t"
        "movl %%eax,-0x40(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LCollationLeft_%=\n\t"
        ".globl " NFS_LOCALE_COLLATION_LEFT_STACK_FILTER_SYMBOL "\n"
        NFS_LOCALE_COLLATION_LEFT_STACK_FILTER_SYMBOL ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_LOCALE_COLLATION_LEFT_STACK_HANDLER_SYMBOL "\n"
        NFS_LOCALE_COLLATION_LEFT_STACK_HANDLER_SYMBOL ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x40(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LCollationLeft_%=:\n\t"
        "leal -0x68(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[left]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%edx,%%edx\n\t"
        "jz .LCollationDone_%=\n\t"
        "movl $1,-4(%%ebp)\n\t"
        "movl -0x44(%%ebp),%%eax\n\t"
        "shll $1,%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x68(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x68(%%ebp),%%edx\n\t"
        "movl %%edx,-0x2c(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LCollationRight_%=\n\t"
        ".globl " NFS_LOCALE_COLLATION_RIGHT_STACK_FILTER_SYMBOL "\n"
        NFS_LOCALE_COLLATION_RIGHT_STACK_FILTER_SYMBOL ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_LOCALE_COLLATION_RIGHT_STACK_HANDLER_SYMBOL "\n"
        NFS_LOCALE_COLLATION_RIGHT_STACK_HANDLER_SYMBOL ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x2c(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LCollationRight_%=:\n\t"
        "leal -0x68(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[right]\n\t"
        "addl $4,%%esp\n\t"
        ".LCollationDone_%=:\n\t"
        "leal -0x74(%%ebp),%%esp\n\t"
        "movl -0x10(%%ebp),%%ecx\n\t"
        "movl %%ecx,%%fs:0\n\t"
        "movl -0x4c(%%ebp),%%ecx\n\t"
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
        : : [prepare] "i"(&LocaleCollation::Prepare),
            [left] "i"(&LocaleCollation::AfterLeft),
            [right] "i"(&LocaleCollation::AfterRight) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007cae50, nfs::runtime::LocaleCollation::Collate);
NFS_DIAGNOSTIC_CODE(0x007cae50, nfs::runtime::LocaleCollation::Collate);
NFS_BIND_CODE(0x007dae20, nfs::runtime::LocaleCollation::Compare);
NFS_DIAGNOSTIC_CODE(0x007dae20, nfs::runtime::LocaleCollation::Compare);
