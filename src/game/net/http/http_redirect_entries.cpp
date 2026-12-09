#include "game/net/http/http_redirect.h"
#include "core/hook.h"

namespace nfs::net {

// Native855570 borrows ESI, no caller words; the caller ignores EAX.
void __attribute__((naked, noipa)) FollowLocation_855570() {
    asm volatile("pushl %%esi\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&HttpRedirect::Follow) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00855570, nfs::net::FollowLocation_855570);
NFS_DIAGNOSTIC_CODE(0x00855570, nfs::net::FollowLocation_855570);
