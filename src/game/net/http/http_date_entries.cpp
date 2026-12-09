#include "game/net/http/http_date.h"
#include "core/hook.h"

namespace nfs::net {

// Native854510 consumes text in EAX, no stack words, and returns full EAX.
unsigned __attribute__((naked, noipa)) ParseHttpDate_854510() {
    asm volatile("pushl %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "call %P0\n\taddl $4,%%esp\n\t.cfi_adjust_cfa_offset -4\n\tret"
        :: "i"(&HttpDate::Parse) : "memory");
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00854510, nfs::net::ParseHttpDate_854510);
NFS_DIAGNOSTIC_CODE(0x00854510, nfs::net::ParseHttpDate_854510);
