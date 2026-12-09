#include "game/net/transport/peer_reply_status.h"
#include "core/hook.h"

namespace nfs::net {
// Native863CC0: destination in EBX, original S+4 text cell, cdecl RET0.
// The 0x20 value bytes and following cookie stay in the caller-facing frame.
const char* __attribute__((naked, noipa)) ReadPeerReplyStatusEntry_863cc0(
        const char*) {
    asm volatile("subl $0x24,%%esp\n\t.cfi_adjust_cfa_offset 36\n\t"
                 "leal 0x28(%%esp),%%eax\n\t"
                 "movl %%esp,%%edx\n\t"
                 "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "pushl %%ebx\n\t.cfi_adjust_cfa_offset 4\n\t"
                 "call %P[read]\n\t"
                 "addl $12,%%esp\n\t.cfi_adjust_cfa_offset -12\n\t"
                 "addl $0x24,%%esp\n\t.cfi_adjust_cfa_offset -36\n\tret"
                 :: [read] "i"(&PeerReplyStatus::ReadIncoming) : "memory");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00863cc0, nfs::net::ReadPeerReplyStatusEntry_863cc0);
NFS_DIAGNOSTIC_CODE(0x00863cc0, nfs::net::ReadPeerReplyStatusEntry_863cc0);
