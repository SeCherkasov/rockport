#include "game/runtime/exceptions/exception_catch_dispatch.h"
#include "core/hook.h"

namespace nfs::runtime {
// Keep original S+4..S+44 homes live through all dispatch callbacks.
__attribute__((naked, noipa)) void ExceptionCatchDispatch::Dispatch(
    void*, void*, void*, void*, void*, void*, void*, void*, int, void*,
    unsigned char) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P[body]\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        : : [body] "i"(&DispatchIncoming) : "memory");
}
}  // namespace nfs::runtime
NFS_DIAGNOSTIC_CODE(0x007cfdf0, nfs::runtime::ExceptionCatchDispatch::Dispatch);
