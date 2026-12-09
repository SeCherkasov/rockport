#include "platform/debug_break.h"
#include "core/hook.h"

namespace nfs::platform {

// Both original entries are INT3 followed by a bare RET.
__attribute__((naked, noipa)) void BreakIntoDebugger() {
    asm volatile("int3\n\tret");
    __builtin_unreachable();
}

}  // namespace nfs::platform

NFS_DIAGNOSTIC_CODE(0x0045cd20, nfs::platform::BreakIntoDebugger);
NFS_DIAGNOSTIC_CODE(0x00461b30, nfs::platform::BreakIntoDebugger);
