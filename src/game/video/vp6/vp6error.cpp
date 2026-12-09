#include "core/hook.h"
#include "core/opaque.h"
#include "game/video/vp6/vp6_scan_order.h"

// A squared-error sum over one 8x8 block in VP6 zigzag order.
// No caller or reference in the original image.

namespace nfs::video {

// 0x007FD527, 82 bytes. For each of the 64 positions k: the product of
// the signed halves `second[k]` and `third[k]`, less the signed half of
// `first` at the zigzag index table[k]; the squares are summed (dword
// arithmetic, wrapping) and the sum times four is stored at `*out` and
// answered (eax holds it at `ret`). The loop runs on the table pointer
// against 0x008C45B8, compared signed. Cdecl, four words, `leave; ret`.
int Error_7fd527(const short* first, const short* second, const short* third,
                 int* out) {
    const auto& catalog = ScanOrderCatalog();
    const unsigned* order = ::nfs::Opaque(catalog.ZigZag());
    const unsigned* const end = ::nfs::Opaque(catalog.Forward());
    unsigned sum = 0;
    const short* scale = third;
    const short* level = second;
    do {
        const unsigned product = static_cast<unsigned>(*level) *
                                 static_cast<unsigned>(*scale);
        const unsigned error =
            product - static_cast<unsigned>(first[*order]);
        sum += error * error;
        ++scale;
        ++level;
        ++order;
    } while (reinterpret_cast<int>(order) < reinterpret_cast<int>(end));
    const int result = static_cast<int>(sum << 2);
    *out = result;
    return result;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007fd527, nfs::video::Error_7fd527);
NFS_DIAGNOSTIC_CODE(0x007fd527, nfs::video::Error_7fd527);
