#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// GatherBytes, EA library unit 15.

namespace nfs::video {
// 0x007FF091, 49 bytes. Gathers bytes: takes one byte every `pitch`
// 16-bit units of the source and stores it every `step` bytes of the
// destination until `step * count` bytes are spanned (unsigned jbe/jb at
// 0x007FF0A5 and 0x007FF0BB). The third, fourth and seventh words are
// not read. cdecl, ret.
void GatherBytes_7ff091(const unsigned char* source, unsigned pitch,
                        unsigned, unsigned, unsigned char* destination,
                        unsigned step, unsigned, unsigned count) {
    // The barrier keeps the walk a byte at a time, as the original's is,
    // instead of a vectorised copy with alias checks.
    const unsigned span = step * count;
    for (unsigned at = 0; at < span; at += step) {
        destination[at] = *source;
        source = ::nfs::Opaque(source + pitch * 2u);
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007ff091, nfs::video::GatherBytes_7ff091);
NFS_DIAGNOSTIC_CODE(0x007ff091, nfs::video::GatherBytes_7ff091);
