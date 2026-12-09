#include "game/runtime/exceptions/exception_catch_object.h"
#include "platform/native_seh_unwind.h"
#include "core/hook.h"

#define NFS_BUILD_CXX_CATCH_OBJECT_SCOPE_SYMBOL "nfs_build_cxx_catch_object_scope"
#define NFS_CXX_COPY_FAULT_FILTER_SYMBOL "nfs_cxx_copy_fault_filter"
#define NFS_CXX_COPY_FAULT_HANDLER_SYMBOL "nfs_cxx_copy_fault_handler"

namespace nfs::runtime {

extern "C" int CxxCopyFaultFilter() __asm__(NFS_CXX_COPY_FAULT_FILTER_SYMBOL);
extern "C" void CxxCopyFaultHandler() __asm__(NFS_CXX_COPY_FAULT_HANDLER_SYMBOL);

extern "C" __attribute__((used)) constinit const platform::NativeScopeTableEntry buildCatchObjectScope
    __asm__(NFS_BUILD_CXX_CATCH_OBJECT_SCOPE_SYMBOL) = {
        0xffffffffu, &CxxCopyFaultFilter, &CxxCopyFaultHandler,
    };

// Only the EH3 frame and its two parent-EBP funclets need physical assembly.
// Original EBP-28 holds the chosen destination; EBP-24 holds saved ESP.
__attribute__((naked, noipa)) void ExceptionCatchObject::Build(
    void*, void*, void*, void*) {
    asm volatile(
        "push %%ebp\n\t.cfi_adjust_cfa_offset 4\n\t.cfi_offset 5,-8\n\t"
        "mov %%esp,%%ebp\n\t.cfi_def_cfa_register 5\n\t"
        "push $-1\n\tpush $" NFS_BUILD_CXX_CATCH_OBJECT_SCOPE_SYMBOL "\n\t"
        "push $" NFS_HANDLE_NATIVE_SCOPE_FRAME_SYMBOL "\n\t"
        "mov %%fs:0,%%eax\n\tpush %%eax\n\tmov %%esp,%%fs:0\n\t"
        "sub $12,%%esp\n\t"
        "push %%ebx\n\t.cfi_offset 3,-40\n\t"
        "push %%esi\n\t.cfi_offset 6,-44\n\t"
        "push %%edi\n\t.cfi_offset 7,-48\n\t"
        "mov %%esp,-24(%%ebp)\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\t"
        "lea -28(%%ebp),%%eax\n\tpush %%eax\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[prepare]\n\t"
        "lea -40(%%ebp),%%esp\n\ttest %%eax,%%eax\n\tje 1f\n\t"
        "movl $0,-4(%%ebp)\n\t"
        "and $-16,%%esp\n\tsub $8,%%esp\n\tpush -28(%%ebp)\n\t"
        "lea 8(%%ebp),%%eax\n\tpush %%eax\n\tcall %P[copy]\n\t"
        "lea -40(%%ebp),%%esp\n\tmovl $-1,-4(%%ebp)\n\tjmp 1f\n\t"
        ".globl " NFS_CXX_COPY_FAULT_FILTER_SYMBOL "\n"
        NFS_CXX_COPY_FAULT_FILTER_SYMBOL ":\n\t"
        "mov $1,%%eax\n\tret\n\t"
        ".globl " NFS_CXX_COPY_FAULT_HANDLER_SYMBOL "\n"
        NFS_CXX_COPY_FAULT_HANDLER_SYMBOL ":\n\t"
        "mov -24(%%ebp),%%esp\n\tand $-16,%%esp\n\tcall %P[terminate]\n\t"
        "mov -24(%%ebp),%%esp\n\t"
        "1:\n\tmov -16(%%ebp),%%ecx\n\tmov %%ecx,%%fs:0\n\t"
        "pop %%edi\n\t.cfi_restore 7\n\tpop %%esi\n\t.cfi_restore 6\n\t"
        "pop %%ebx\n\t.cfi_restore 3\n\tmov %%ebp,%%esp\n\tpop %%ebp\n\t"
        ".cfi_def_cfa 4,4\n\t.cfi_restore 5\n\tret"
        : : [prepare] "i"(&PrepareIncoming), [copy] "i"(&CopyIncoming),
            [terminate] "i"(&TerminateCopyFault) : "memory");
}
}  // namespace nfs::runtime
NFS_DIAGNOSTIC_CODE(0x007d0130, nfs::runtime::ExceptionCatchObject::Build);
