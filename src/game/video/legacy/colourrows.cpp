#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// A colour row routine of the movie player in MMX; belongs next to
// video/blenddispatch.cpp (0x007F95C3, its one caller, which calls it as
// RowFn by address).

namespace nfs::video {

// 0x007F91BD, 106 bytes. Converts one row: per turn one byte of each chroma
// plane picks a four-word entry of 0x00908E48 (first chroma) and of
// 0x00909648 (second), summed (`paddw`); two luma bytes pick two entries of
// 0x00908648, each added to that sum (`paddw`), and the two are packed to
// eight bytes with unsigned saturation (`packuswb`, first luma low) and
// stored at the output, which steps by 8 until it equals `end` (`cmp;
// jne`, the first turn unconditional). No `emms`: the caller does it.
// cdecl, five words, bare `ret`.
__attribute__((target("mmx"))) void ConvertRow_7f91bd(
    const unsigned char* luma, const unsigned char* first,
    const unsigned char* second, unsigned char* out,
    const unsigned char* end) {
    const __m64* const lumaTable =
        reinterpret_cast<const __m64*>(NFS_AT(data_00908648));
    const __m64* const firstTable =
        reinterpret_cast<const __m64*>(NFS_AT(data_00908E48));
    const __m64* const secondTable =
        reinterpret_cast<const __m64*>(NFS_AT(data_00909648));
    do {
        __m64 chroma = firstTable[*first++];
        const __m64 other = secondTable[*second++];
        chroma = _mm_add_pi16(chroma, other);
        __m64 left = lumaTable[luma[0]];
        __m64 right = lumaTable[luma[1]];
        luma += 2;
        left = _mm_add_pi16(left, chroma);
        right = _mm_add_pi16(right, chroma);
        out += 8;
        *reinterpret_cast<__m64*>(out - 8) = _mm_packs_pu16(left, right);
    } while (out != end);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f91bd, nfs::video::ConvertRow_7f91bd);
NFS_DIAGNOSTIC_CODE(0x007f91bd, nfs::video::ConvertRow_7f91bd);
