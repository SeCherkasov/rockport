#include "game/net/http/http_response_head.h"
#include "core/hook.h"

namespace nfs::net {

// Native854CF0 borrows the request in ESI, has no stack words, and returns int.
int __attribute__((naked, noipa)) ReadAnswerHead_854cf0() {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&HttpResponseHead::Parse) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00854cf0, nfs::net::ReadAnswerHead_854cf0);
NFS_DIAGNOSTIC_CODE(0x00854cf0, nfs::net::ReadAnswerHead_854cf0);
