#include "game/runtime/locale/multibyte_state.h"
#include "core/hook.h"
namespace nfs::runtime {
// Lock/resolve/allocation callbacks precede later accesses to this input cell.
__attribute__((naked, noipa)) int MultibyteState::SetCodePage(int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&MultibyteState::Apply) : "memory");
}
}
NFS_BIND_CODE(0x007dd2a0, nfs::runtime::MultibyteState::SetCodePage);
NFS_DIAGNOSTIC_CODE(0x007dd2a0, nfs::runtime::MultibyteState::SetCodePage);
