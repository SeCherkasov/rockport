#include "game/runtime/locale/state.h"
#include "core/hook.h"

namespace nfs::runtime {
// Preserve the caller's two actual cells across lock/allocation callbacks.
__attribute__((naked, noipa)) char* LocaleState::SetLocale(int, const char*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\tadd $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&LocaleState::SelectIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007d31c0, nfs::runtime::LocaleState::SetLocale);
NFS_DIAGNOSTIC_CODE(0x007d31c0, nfs::runtime::LocaleState::SetLocale);
