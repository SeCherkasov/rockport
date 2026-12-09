#include "platform/startup.h"

#include <windows.h>

namespace {

// The original runtime can leave through its ExitProcess slot after the
// normal cleanup list. Finalize platform state before the system call.
[[noreturn]] void WINAPI ExitThroughPlatformShutdown(UINT code) {
    nfs::platform::FinishProcess();
    ::ExitProcess(code);
}

}  // namespace

extern "C" {
decltype(&ExitThroughPlatformShutdown) nfs_exit_slot = &ExitThroughPlatformShutdown;
}
