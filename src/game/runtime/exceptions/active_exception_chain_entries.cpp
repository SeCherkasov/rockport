#include "game/runtime/exceptions/active_exception_chain.h"
#include "core/hook.h"

namespace nfs::runtime {
// Each front passes the original S+4 home, rather than a copied argument.
__attribute__((naked, noipa)) int ActiveExceptionChain::IsAbsent(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&IsAbsentIncoming) : "memory");
}
__attribute__((naked, noipa)) void ActiveExceptionChain::Unlink(
    ExceptionChainNode*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&UnlinkIncoming) : "memory");
}
}  // namespace nfs::runtime
NFS_DIAGNOSTIC_CODE(0x007c5050, nfs::runtime::ActiveExceptionChain::Link);
NFS_DIAGNOSTIC_CODE(0x007c5080, nfs::runtime::ActiveExceptionChain::IsAbsent);
NFS_DIAGNOSTIC_CODE(0x007c50b0, nfs::runtime::ActiveExceptionChain::Unlink);
