#include "game/net/transport/peer_reply_fields.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::net {
// EAX key, EDX capacity, ECX text; original S+4 output and S+8 indexed.
// Only this historical boundary borrows the native register contract.
int __attribute__((naked, noipa)) ReadPeerReplyFieldEntry_863c10() {
    asm volatile("pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "leal 8(%%esp),%%ecx\n\tpushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl 4(%%esp)\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $20,%%esp\n\t.cfi_adjust_cfa_offset -20\n\tret"
        :: "i"(&PeerReplyFields::ReadIncoming) : "memory");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x00863c10, nfs::net::ReadPeerReplyFieldEntry_863c10);
NFS_DIAGNOSTIC_CODE(0x00863c10, nfs::net::ReadPeerReplyFieldEntry_863c10);
