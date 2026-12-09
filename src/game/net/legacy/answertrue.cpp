#include "core/hook.h"
#include "core/original.h"

// A member of the world side of the network code that accepts everything.

namespace nfs::net {

// 0x00734D10, 5 bytes. Answers 1 in al (`mov al,1`), neither word read.
// Called by 0x007A0540 on the object it holds in eax, which tests al.
// thiscall, two stack words, `ret 8`.
unsigned char NFS_THISCALL Accept_734d10(void* self, unsigned, unsigned) {
    (void)self;
    return 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x00734d10, nfs::net::Accept_734d10);
NFS_DIAGNOSTIC_CODE(0x00734d10, nfs::net::Accept_734d10);
