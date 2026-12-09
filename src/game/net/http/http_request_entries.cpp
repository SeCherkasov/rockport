#include "game/net/http/http_request.h"
#include "core/hook.h"

namespace nfs::net {

// Borrow the three actual caller words, including the writable URL/path cell.
int __attribute__((naked, noipa)) HttpRequest::Open(void*, const char*, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&HttpRequest::OpenIncoming) : "memory");
}

// The body, length and verb flag remain the original late input cells.
int __attribute__((naked, noipa)) HttpRequest::Send(
    void*, const char*, const char*, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&HttpRequest::SendIncoming) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008550F0, nfs::net::HttpRequest::Open);
NFS_DIAGNOSTIC_CODE(0x008550F0, nfs::net::HttpRequest::Open);

NFS_BIND_CODE(0x00855B30, nfs::net::HttpRequest::Send);
NFS_DIAGNOSTIC_CODE(0x00855B30, nfs::net::HttpRequest::Send);
