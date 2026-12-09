#include <mmintrin.h>

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// The MMX form of the vertical 1-2-1 filter of the movie decoder; belongs
// next to video/rowfilter.cpp (0x008128FE, the SSE2 form). 0x00801939
// (video/decoderroutines.cpp) installs it at 0x009C6A88 when the CPU has
// MMX but not SSE2; video/framepass.cpp calls the slot as the luma combine.
// No `emms` here: the MMX state is left to the caller.

namespace nfs::video {

// 0x0080F601, 225 bytes. Filters a plane of `rows` rows of `width` bytes
// from `source` to `target`, both stepping by `pitch`. The first row is
// copied as it is (`rep movsd` then `rep movsb`); with more than two rows
// (`dec; cmp eax,1; jle` past the loop), each of the rows - 2 middle ones
// is (above + 2 * row + below + 2) >> 2 per byte: `movq` eight bytes of
// each, both halves widened with zero (`punpcklbw`/`punpckhbw`), the four
// words of 2 at 0x0090B260 added to each half of the upper row (`paddw`
// from memory), the middle row shifted left once, the sum shifted right
// arithmetically by 2 and packed back with unsigned saturation
// (`packuswb`, low half first), eight bytes a turn, the first
// unconditional, then `cmp ecx,ebx; jl` (signed). The target row steps
// before each filtered row, the source row after. Last, the row after the
// last source row reached is copied to the row after the last target row
// reached. cdecl, five words, bare `ret`.
__attribute__((target("mmx"))) void FilterRows_80f601(
    const unsigned char* source, unsigned char* target, unsigned width,
    int rows, int pitch) {
    ::nfs::CopyBlock(target, source, width);
    int left = rows - 1;
    if (left > 1) {
        left -= 1;
        const __m64 zero = _mm_setzero_si64();
        const __m64* const two = reinterpret_cast<const __m64*>(NFS_AT(data_0090B260));
        do {
            target += pitch;
            const unsigned char* const above = source;
            const unsigned char* const middle = source + pitch;
            const unsigned char* const below = middle + pitch;
            int x = 0;
            do {
                const __m64 up = *reinterpret_cast<const __m64*>(above + x);
                const __m64 centre =
                    *reinterpret_cast<const __m64*>(middle + x);
                __m64 low = _mm_unpacklo_pi8(up, zero);
                const __m64 down =
                    *reinterpret_cast<const __m64*>(below + x);
                __m64 high = _mm_unpackhi_pi8(up, zero);
                __m64 centreLow = _mm_unpacklo_pi8(centre, zero);
                low = _mm_add_pi16(low, *two);
                high = _mm_add_pi16(high, *two);
                __m64 centreHigh = _mm_unpackhi_pi8(centre, zero);
                centreLow = _mm_slli_pi16(centreLow, 0x1);
                centreHigh = _mm_slli_pi16(centreHigh, 0x1);
                low = _mm_add_pi16(low, centreLow);
                high = _mm_add_pi16(high, centreHigh);
                low = _mm_add_pi16(low, _mm_unpacklo_pi8(down, zero));
                high = _mm_add_pi16(high, _mm_unpackhi_pi8(down, zero));
                low = _mm_srai_pi16(low, 0x2);
                high = _mm_srai_pi16(high, 0x2);
                *reinterpret_cast<__m64*>(target + x) =
                    _mm_packs_pu16(low, high);
                x += 0x8;
            } while (x < static_cast<int>(width));
            source += pitch;
        } while (--left != 0);
    }
    ::nfs::CopyBlock(target + pitch, source + pitch, width);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0080f601, nfs::video::FilterRows_80f601);
NFS_DIAGNOSTIC_CODE(0x0080f601, nfs::video::FilterRows_80f601);
