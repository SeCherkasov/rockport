#include "core/field.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/preserve.h"

namespace nfs::sweep49 {

// 0x00845B90 -- unpack a nine-bit colour into four bytes. Each channel is
// three bits stretched over eight: the three bits twice and then their top two
// again, which is what `(c<<3|c)<<2 | c>>1` spells. A packed value of zero is
// read as white.
void Unpack_845b90(unsigned char* out, int packed) {
    if (packed == 0) { packed = 0x1ff; }

    unsigned char red = static_cast<unsigned char>((packed >> 6) & 7);
    unsigned char green = static_cast<unsigned char>((packed >> 3) & 7);
    unsigned char blue = static_cast<unsigned char>(packed & 7);

    unsigned char wideRed = static_cast<unsigned char>((red << 3) | red);
    wideRed = static_cast<unsigned char>((wideRed << 2) | (red >> 1));
    unsigned char wideGreen = static_cast<unsigned char>((green << 3) | green);
    wideGreen = static_cast<unsigned char>((wideGreen << 2) | (green >> 1));
    unsigned char wideBlue = static_cast<unsigned char>((blue << 3) | blue);
    wideBlue = static_cast<unsigned char>((wideBlue << 2) | (blue >> 1));

    out[0] = wideRed;
    out[1] = wideGreen;
    out[2] = wideBlue;
    out[3] = 0xffu;
}
NFS_BIND_CODE(0x00845b90, nfs::sweep49::Unpack_845b90);
NFS_DIAGNOSTIC_CODE(0x00845b90, nfs::sweep49::Unpack_845b90);

}  // namespace nfs::sweep49
