#include "game/net/http/http_response_body.h"
#include "core/hook.h"

namespace nfs::net {

int __attribute__((naked, noipa)) HttpResponseBody::Read(void*, void*, int, int) {
    asm volatile("leal 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&HttpResponseBody::ReadIncoming) : "memory");
}

// Native854EF0 borrows ESI and one caller-cleaned room word.
int __attribute__((naked, noipa)) Available_854ef0() {
    asm volatile("movl 4(%%esp),%%eax\n\tpushl %%eax\n\t"
        ".cfi_adjust_cfa_offset 4\n\tpushl %%esi\n\t"
        ".cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "addl $8,%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret"
        :: "i"(&HttpResponseBody::TakeChunk) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x008559B0, nfs::net::HttpResponseBody::Read);
NFS_DIAGNOSTIC_CODE(0x008559B0, nfs::net::HttpResponseBody::Read);
NFS_BIND_CODE(0x00854EF0, nfs::net::Available_854ef0);
NFS_DIAGNOSTIC_CODE(0x00854EF0, nfs::net::Available_854ef0);
