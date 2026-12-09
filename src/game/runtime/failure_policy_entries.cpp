#include "game/runtime/failure_policy.h"
#include "core/hook.h"

namespace nfs::runtime {
// The banner runs before native reads S+4, so borrow that physical argument.
__attribute__((naked, noipa)) void FailurePolicy::ReportAndExit(int) {
    asm volatile(
        "leal 4(%%esp),%%eax\n\t"
        "pushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\t"
        "call %P[body]\n\t"
        "addl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\t"
        "ret"
        : : [body] "i"(&FailurePolicy::ReportIncoming) : "memory");
}
} // namespace nfs::runtime
NFS_BIND_CODE(0x007c4240, nfs::runtime::FailurePolicy::ReportAndExit);
NFS_DIAGNOSTIC_CODE(0x007c4240, nfs::runtime::FailurePolicy::ReportAndExit);
NFS_BIND_CODE(0x007c5200, nfs::runtime::FailurePolicy::PureVirtualCall);
NFS_DIAGNOSTIC_CODE(0x007c5200, nfs::runtime::FailurePolicy::PureVirtualCall);
NFS_BIND_CODE(0x007deff0, nfs::runtime::FailurePolicy::Abort);
NFS_DIAGNOSTIC_CODE(0x007deff0, nfs::runtime::FailurePolicy::Abort);
