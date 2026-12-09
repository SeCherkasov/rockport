#include "game/runtime/signal_actions_detail.h"
#include "core/hook.h"

namespace nfs::runtime {

// Stdcall one-word callback. Borrow the original event cell until Lock
// returns, rather than sampling it in an ordinary forwarding wrapper.
__attribute__((naked, noipa)) int NFS_STDCALL ConsoleSignalEntries::Capture(int) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "add $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret $4"
        :: "i"(&SignalActions::CaptureConsoleIncoming) : "memory");
}

}  // namespace nfs::runtime

NFS_BIND_CODE(0x007dce20, nfs::runtime::ConsoleSignalEntries::Capture);
NFS_DIAGNOSTIC_CODE(0x007dce20, nfs::runtime::ConsoleSignalEntries::Capture);
