#include "game/frontend/input/action_queue_channels.h"
#include "core/hook.h"

namespace nfs::frontend {

// 0x00514A10 holds the index, but borrows original S8 until after the first
// callback. The private packet protects both original words from spill reuse.
void NFS_THISCALL ActionQueueChannels::Reset(ActionQueueChannels*, unsigned,
                                            unsigned) {
    asm volatile("leal 8(%%esp), %%edx\n\t"
                 "movl 4(%%esp), %%eax\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P0\n\t"
                 "addl $12, %%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "ret $8\n\t"
                 : : "i"(&ActionQueueChannels::ResetFromCells));
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x005149e0, nfs::frontend::ActionQueueChannels::Drain);
NFS_DIAGNOSTIC_CODE(0x005149e0, nfs::frontend::ActionQueueChannels::Drain);
NFS_BIND_CODE(0x00514a10, nfs::frontend::ActionQueueChannels::Reset);
NFS_DIAGNOSTIC_CODE(0x00514a10, nfs::frontend::ActionQueueChannels::Reset);
NFS_BIND_CODE(0x00514a60, nfs::frontend::ActionQueueChannels::ActiveDevice);
NFS_DIAGNOSTIC_CODE(0x00514a60, nfs::frontend::ActionQueueChannels::ActiveDevice);
NFS_BIND_CODE(0x00514ae0, nfs::frontend::ActionQueueChannels::IsEnabled);
NFS_DIAGNOSTIC_CODE(0x00514ae0, nfs::frontend::ActionQueueChannels::IsEnabled);
