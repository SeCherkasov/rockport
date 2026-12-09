#include "game/runtime/locale/text_mapping.h"
#include "platform/native_stack_guard.h"
#include "platform/native_seh_unwind.h"
#include "core/hook.h"

#define NFS_LOCALE_MAPPING_STACK_SCOPE_SYMBOL "nfs_locale_mapping_stack_scope"
#define NFS_LOCALE_MAPPING_NARROW_STACK_FILTER_SYMBOL "nfs_locale_mapping_narrow_stack_filter"
#define NFS_LOCALE_MAPPING_NARROW_STACK_HANDLER_SYMBOL "nfs_locale_mapping_narrow_stack_handler"
#define NFS_LOCALE_MAPPING_INPUT_STACK_FILTER_SYMBOL "nfs_locale_mapping_input_stack_filter"
#define NFS_LOCALE_MAPPING_INPUT_STACK_HANDLER_SYMBOL "nfs_locale_mapping_input_stack_handler"
#define NFS_LOCALE_MAPPING_OUTPUT_STACK_FILTER_SYMBOL "nfs_locale_mapping_output_stack_filter"
#define NFS_LOCALE_MAPPING_OUTPUT_STACK_HANDLER_SYMBOL "nfs_locale_mapping_output_stack_handler"

namespace nfs::runtime {

extern "C" int LocaleMappingNarrowStackFilter() __asm__(NFS_LOCALE_MAPPING_NARROW_STACK_FILTER_SYMBOL);
extern "C" void LocaleMappingNarrowStackHandler() __asm__(NFS_LOCALE_MAPPING_NARROW_STACK_HANDLER_SYMBOL);
extern "C" int LocaleMappingInputStackFilter() __asm__(NFS_LOCALE_MAPPING_INPUT_STACK_FILTER_SYMBOL);
extern "C" void LocaleMappingInputStackHandler() __asm__(NFS_LOCALE_MAPPING_INPUT_STACK_HANDLER_SYMBOL);
extern "C" int LocaleMappingOutputStackFilter() __asm__(NFS_LOCALE_MAPPING_OUTPUT_STACK_FILTER_SYMBOL);
extern "C" void LocaleMappingOutputStackHandler() __asm__(NFS_LOCALE_MAPPING_OUTPUT_STACK_HANDLER_SYMBOL);

extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry
    localeMappingStackScope[3] __asm__(NFS_LOCALE_MAPPING_STACK_SCOPE_SYMBOL) = {
        {0xffffffffu, &LocaleMappingNarrowStackFilter, &LocaleMappingNarrowStackHandler},
        {0xffffffffu, &LocaleMappingInputStackFilter, &LocaleMappingInputStackHandler},
        {0xffffffffu, &LocaleMappingOutputStackFilter, &LocaleMappingOutputStackHandler},
    };

// Three native stack probes have independently recoverable SEH states. This
// front also lends the real eight input cells to the C++ mapping stages.
__attribute__((naked, noipa)) int LocaleTextMapping::Map(
    unsigned, unsigned, const char*, int, char*, int, unsigned, int) {
    asm volatile(
        "pushl %%ebp\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        ".cfi_offset 5,-8\n\t"
        "movl %%esp,%%ebp\n\t"
        ".cfi_def_cfa_register 5\n\t"
        "pushl $-1\n\t"
        "pushl $" NFS_LOCALE_MAPPING_STACK_SCOPE_SYMBOL "\n\t"
        "pushl $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "movl %%fs:0,%%eax\n\t"
        "pushl %%eax\n\t"
        "movl %%esp,%%fs:0\n\t"
        "subl $0x48,%%esp\n\t"
        "pushl %%ebx\n\t"
        ".cfi_offset 3,-100\n\t"
        "pushl %%esi\n\t"
        ".cfi_offset 6,-104\n\t"
        "pushl %%edi\n\t"
        ".cfi_offset 7,-108\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "leal -0x58(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[prepare]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%edx,%%edx\n\t"
        "jz .LMapDone_%=\n\t"
        "cmpl $1,%%edx\n\t"
        "jne .LMapWideInput_%=\n\t"

        "movl $0,-4(%%ebp)\n\t"
        "movl -0x20(%%ebp),%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x50(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x50(%%ebp),%%eax\n\t"
        "movl %%eax,-0x28(%%ebp)\n\t"
        "leal -0x58(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[zeroNarrow]\n\t"
        "addl $4,%%esp\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LMapNarrowFinish_%=\n\t"
        ".globl " NFS_LOCALE_MAPPING_NARROW_STACK_FILTER_SYMBOL "\n"
        NFS_LOCALE_MAPPING_NARROW_STACK_FILTER_SYMBOL ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_LOCALE_MAPPING_NARROW_STACK_HANDLER_SYMBOL "\n"
        NFS_LOCALE_MAPPING_NARROW_STACK_HANDLER_SYMBOL ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x28(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LMapNarrowFinish_%=:\n\t"
        "leal -0x58(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[finishNarrow]\n\t"
        "addl $4,%%esp\n\t"
        "jmp .LMapDone_%=\n\t"

        ".LMapWideInput_%=:\n\t"
        "movl $1,-4(%%ebp)\n\t"
        "movl -0x44(%%ebp),%%eax\n\t"
        "shll $1,%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x54(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x54(%%ebp),%%edx\n\t"
        "movl %%edx,-0x40(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LMapWidePrepare_%=\n\t"
        ".globl " NFS_LOCALE_MAPPING_INPUT_STACK_FILTER_SYMBOL "\n"
        NFS_LOCALE_MAPPING_INPUT_STACK_FILTER_SYMBOL ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_LOCALE_MAPPING_INPUT_STACK_HANDLER_SYMBOL "\n"
        NFS_LOCALE_MAPPING_INPUT_STACK_HANDLER_SYMBOL ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x40(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LMapWidePrepare_%=:\n\t"
        "leal -0x58(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[prepareWide]\n\t"
        "addl $4,%%esp\n\t"
        "testl %%edx,%%edx\n\t"
        "jz .LMapDone_%=\n\t"

        "movl $2,-4(%%ebp)\n\t"
        "movl -0x48(%%ebp),%%eax\n\t"
        "shll $1,%%eax\n\t"
        "addl $3,%%eax\n\t"
        "andl $-4,%%eax\n\t"
        "call " NFS_PROBE_STACK_PAGES_SYMBOL "\n\t"
        "movl %%esp,-0x58(%%ebp)\n\t"
        "movl %%esp,-0x18(%%ebp)\n\t"
        "movl -0x58(%%ebp),%%edx\n\t"
        "movl %%edx,-0x34(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        "jmp .LMapWideFinish_%=\n\t"
        ".globl " NFS_LOCALE_MAPPING_OUTPUT_STACK_FILTER_SYMBOL "\n"
        NFS_LOCALE_MAPPING_OUTPUT_STACK_FILTER_SYMBOL ":\n\t"
        "movl $1,%%eax\n\t"
        "ret\n\t"
        ".globl " NFS_LOCALE_MAPPING_OUTPUT_STACK_HANDLER_SYMBOL "\n"
        NFS_LOCALE_MAPPING_OUTPUT_STACK_HANDLER_SYMBOL ":\n\t"
        "movl -0x18(%%ebp),%%esp\n\t"
        "call " NFS_RESTORE_STACK_GUARD_PAGE_SYMBOL "\n\t"
        "movl $0,-0x34(%%ebp)\n\t"
        "movl $-1,-4(%%ebp)\n\t"
        ".LMapWideFinish_%=:\n\t"
        "leal -0x58(%%ebp),%%eax\n\t"
        "pushl %%eax\n\t"
        "call %P[finishWide]\n\t"
        "addl $4,%%esp\n\t"
        ".LMapDone_%=:\n\t"
        "leal -0x64(%%ebp),%%esp\n\t"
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
        : : [prepare] "i"(&LocaleTextMapping::Prepare),
            [zeroNarrow] "i"(&LocaleTextMapping::ZeroNarrow),
            [finishNarrow] "i"(&LocaleTextMapping::FinishNarrow),
            [prepareWide] "i"(&LocaleTextMapping::PrepareWideMapping),
            [finishWide] "i"(&LocaleTextMapping::FinishWideMapping)
        : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007d4090, nfs::runtime::LocaleTextMapping::Map);
NFS_DIAGNOSTIC_CODE(0x007d4090, nfs::runtime::LocaleTextMapping::Map);
