#include "game/net/http/http_fetch.h"
#include "core/hook.h"

namespace nfs::net {

// The native close entry borrows ESI, without consuming any caller words.
void __attribute__((naked, noipa)) CloseFetch_863140() {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t"
        ".cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&HttpFetch::Close) : "memory");
}

// Native EAX=count, ECX=bytes, EDI=fetch; all three inputs are registers.
int __attribute__((naked, noipa)) SendFetch_863200() {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&HttpFetch::Send) : "memory");
}

int __attribute__((naked, noipa)) ReceiveFetch_863230() {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%ecx\n\t.cfi_adjust_cfa_offset 4\n\t"
        "pushl %%edi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $12,%%esp\n\t"
        ".cfi_adjust_cfa_offset -12\n\tret"
        :: "i"(&HttpFetch::Receive) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00863140, nfs::net::CloseFetch_863140);
NFS_DIAGNOSTIC_CODE(0x00863140, nfs::net::CloseFetch_863140);
NFS_BIND_CODE(0x00863200, nfs::net::SendFetch_863200);
NFS_DIAGNOSTIC_CODE(0x00863200, nfs::net::SendFetch_863200);
NFS_BIND_CODE(0x00863230, nfs::net::ReceiveFetch_863230);
NFS_DIAGNOSTIC_CODE(0x00863230, nfs::net::ReceiveFetch_863230);
NFS_BIND_CODE(0x00863260, nfs::net::HttpFetch::Pump);
NFS_DIAGNOSTIC_CODE(0x00863260, nfs::net::HttpFetch::Pump);
