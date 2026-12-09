#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// WidenBlock, EA library unit 15.

namespace nfs::video {
// 0x007FD61E, 95 bytes. Widens an 8x8 block of bytes to halfwords: eight
// rows, the source advancing by the third argument, the destination by
// 0x10 bytes. cdecl, `ret`.
void WidenBlock_7fd61e(const unsigned char* source,
                       unsigned short* destination, int stride) {
    for (unsigned row = 8u; row != 0u; --row) {
        destination[0] = source[0];
        destination[1] = source[1];
        destination[2] = source[2];
        destination[3] = source[3];
        destination[4] = source[4];
        destination[5] = source[5];
        destination[6] = source[6];
        destination[7] = source[7];
        source += stride;
        destination += 8;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fd61e,nfs::video::WidenBlock_7fd61e);
NFS_DIAGNOSTIC_CODE(0x007fd61e,nfs::video::WidenBlock_7fd61e);
