#include "game/runtime/exception_signal_table.h"
#include "core/hook.h"

namespace nfs::runtime {
// Current() and aliased table stores may change the caller's original words.
__attribute__((naked, noipa)) int ExceptionSignalTable::Filter(unsigned, void*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ExceptionSignalTable::FilterIncoming) : "memory");
}
__attribute__((naked, noipa)) SignalAction* ExceptionSignalTable::Find(
    unsigned, SignalAction*) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&ExceptionSignalTable::FindIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007cc000, nfs::runtime::ExceptionSignalTable::Filter);
NFS_DIAGNOSTIC_CODE(0x007cc000, nfs::runtime::ExceptionSignalTable::Filter);
NFS_BIND_CODE(0x007cc1c0, nfs::runtime::ExceptionSignalTable::Find);
NFS_DIAGNOSTIC_CODE(0x007cc1c0, nfs::runtime::ExceptionSignalTable::Find);
NFS_BIND_CODE(0x007cbfd0, nfs::runtime::ExceptionSignalTable::FilterCpp);
NFS_DIAGNOSTIC_CODE(0x007cbfd0, nfs::runtime::ExceptionSignalTable::FilterCpp);
