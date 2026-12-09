#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Bodies of EA library unit 27 that have no file of their own yet.

namespace nfs::net {

// 0x0085A990, 49 bytes. Copies the 8-word head of the record into the
// first out buffer and its 13 words from +0x20 into the second, each only
// when that buffer is given (rep movs at 0x0085A9A5 and 0x0085A9B7).
// Answers 1. cdecl, ret.
int CopyOut_85a990(const unsigned* record, unsigned* head, unsigned* body) {
    if (head != nullptr) {
        ::nfs::CopyWords(head, record, 8u);
    }
    if (body != nullptr) {
        ::nfs::CopyWords(body, record + 8, 13u);
    }
    return 1;
}

}  // namespace nfs::net

NFS_BIND_CODE(0x0085a990, nfs::net::CopyOut_85a990);
NFS_DIAGNOSTIC_CODE(0x0085a990, nfs::net::CopyOut_85a990);
