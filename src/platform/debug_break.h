#pragma once

namespace nfs::platform {

// Stop at a native breakpoint. Execution can resume when the debugger continues.
void BreakIntoDebugger();

}  // namespace nfs::platform

// Naked callers use [breakpoint] "i"(&nfs::platform::BreakIntoDebugger).
// In comparison builds, retain the original breakpoint address.
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
#define NFS_ASM_BREAK_INTO_DEBUGGER "call %P[breakpoint]\n\t"
#else
#define NFS_ASM_BREAK_INTO_DEBUGGER "call 4574496\n\t"
#endif
