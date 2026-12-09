#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
int DecodeBit_806f24(void* coder, unsigned probability);
}  // namespace nfs::video



// DecodeToken, EA library unit 16.

namespace nfs::video {
// 0x0080727C, 245 bytes. Reads one token of the video stream's tree for
// (`slot`, `band`) through the bool decoder at +0x150 (0x00806F24, cdecl,
// two words). The first bit, with the probability at +0x780 + band * 10
// + slot, set answers `slot` itself. Otherwise the nine probabilities at
// +0x7A8 + (band * 10 + slot) * 9 pick the answer: bit 0 clear -> bit 1
// set: 3 + bit 4, clear: 2 * bit 3; bit 0 set -> bit 2 clear: 7 when bit
// 5 is set else 1; bit 2 set -> bit 6 clear: 5 + bit 7, set: 8 + bit 8.
// cdecl, ret.
using BitFn80727c = int(void* coder, unsigned probability);

int DecodeToken_80727c(void* context, int slot, int band) {
    unsigned char* const at = static_cast<unsigned char*>(context);
    void* const coder = at + 0x150;
    BitFn80727c* const bit = ::nfs::Named<BitFn80727c>(&::nfs::video::DecodeBit_806f24);
    if (bit(coder, at[0x780 + band * 10 + slot]) != 0) {
        return slot;
    }
    const unsigned char* const node = at + (band * 10 + slot) * 9 + 0x7a8;
    if (bit(coder, node[0]) == 0) {
        if (bit(coder, node[1]) != 0) {
            return bit(coder, node[4]) + 3;
        }
        return bit(coder, node[3]) * 2;
    }
    if (bit(coder, node[2]) == 0) {
        return bit(coder, node[5]) != 0 ? 7 : 1;
    }
    if (bit(coder, node[6]) == 0) {
        return bit(coder, node[7]) + 5;
    }
    return bit(coder, node[8]) + 8;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0080727c, nfs::video::DecodeToken_80727c);
NFS_DIAGNOSTIC_CODE(0x0080727c, nfs::video::DecodeToken_80727c);
