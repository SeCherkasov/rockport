#include "game/net/transport/peer_lookup_sessions.h"
#include "core/hook.h"
namespace nfs::net {
void* __attribute__((naked, noipa)) CreatePeerSessionEntry_8642f0() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&PeerLookupSessions::CreateIncoming) : "memory");
}
int __attribute__((naked, noipa)) ClosePeerSessionEntry_8646a0() {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&PeerLookupSessions::CloseIncoming) : "memory");
}
}  // namespace nfs::net
NFS_BIND_CODE(0x008642f0, nfs::net::CreatePeerSessionEntry_8642f0);
NFS_DIAGNOSTIC_CODE(0x008642f0, nfs::net::CreatePeerSessionEntry_8642f0);
NFS_BIND_CODE(0x00864400, nfs::net::PeerLookupSessions::Destroy);
NFS_DIAGNOSTIC_CODE(0x00864400, nfs::net::PeerLookupSessions::Destroy);
NFS_BIND_CODE(0x008646a0, nfs::net::ClosePeerSessionEntry_8646a0);
NFS_DIAGNOSTIC_CODE(0x008646a0, nfs::net::ClosePeerSessionEntry_8646a0);
