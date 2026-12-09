#include "game/lua/state/coroutine.h"
#include "core/hook.h"

namespace nfs::lua {
namespace {
int ReportResumeError(const char* message, ValueStack* state) {
    return Coroutine::ReportResumeError(state, message);
}
}
int __attribute__((naked, noipa)) ResumeError_615080() {
    asm volatile("push %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "push %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\tlea 8(%%esp),%%esp\n\t"
                 ".cfi_adjust_cfa_offset -8\n\tret"
                 :: "i"(&ReportResumeError) : "memory");
}
}

NFS_BIND_CODE(0x006138b0, nfs::lua::Coroutine::Yield);
NFS_DIAGNOSTIC_CODE(0x006138b0, nfs::lua::Coroutine::Yield);
NFS_BIND_CODE(0x006150e0, nfs::lua::Coroutine::Resume);
NFS_DIAGNOSTIC_CODE(0x006150e0, nfs::lua::Coroutine::Resume);
NFS_BIND_CODE(0x00615080, nfs::lua::ResumeError_615080);
NFS_DIAGNOSTIC_CODE(0x00615080, nfs::lua::ResumeError_615080);
