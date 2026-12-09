#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"

// SmallEnumLookup, zSpeech.obj.

namespace nfs::sweep03 {
// 0x007005b0: 1..0x40 maps through a byte table into one of four constants.
unsigned NFS_STDCALL SmallEnumLookup(unsigned idx) {
    // Read out of the image: sixty-four index bytes at 0x007005F8, and the
    // four branch targets at 0x007005E8 -- 0x7005D8 (1), 0x7005C8 (2),
    // 0x7005D0 (4), 0x7005E0 (0). Nearly every index is 3, which is the
    // answer zero; the four that are not are what this table exists for.
    static const unsigned char kCase[0x40] = {
        0, 0, 3, 0, 3, 3, 3, 1, 3, 3, 3, 3, 3, 3, 3, 2,
        3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0,
        3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3,
        3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 3, 0,
    };
    static const unsigned kValue[4] = {1u, 2u, 4u, 0u};
    unsigned rel = idx - 1u;
    if (rel > 0x3Fu) return 0u;
    return kValue[kCase[rel]];
}

}  // namespace nfs::sweep03

NFS_BIND_CODE(0x007005b0, nfs::sweep03::SmallEnumLookup);
NFS_DIAGNOSTIC_CODE(0x007005b0, nfs::sweep03::SmallEnumLookup);
