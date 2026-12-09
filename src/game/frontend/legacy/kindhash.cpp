#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// KindHash, EA library unit 03.

namespace nfs::frontend {
// 0x007A5EE0, 72 bytes. Maps 1..6 to the hashes 0x69C270C4..0x69C270C9
// (a jump table in the original) and anything else to 0x69C270C3.
// Stdcall, `ret 0x4`.
unsigned NFS_STDCALL KindHash_7a5ee0(int kind) {
    switch (kind) {
    case 1: return 0x69C270C4u;
    case 2: return 0x69C270C5u;
    case 3: return 0x69C270C6u;
    case 4: return 0x69C270C7u;
    case 5: return 0x69C270C8u;
    case 6: return 0x69C270C9u;
    default: return 0x69C270C3u;
    }
}

}  // namespace nfs::frontend

NFS_BIND_CODE(0x007a5ee0, nfs::frontend::KindHash_7a5ee0);
NFS_DIAGNOSTIC_CODE(0x007a5ee0, nfs::frontend::KindHash_7a5ee0);
