#include <emmintrin.h>

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"

// The vertical 1-2-1 filter of the movie decoder, SSE2. 0x00801939
// (video/decoderroutines.cpp) installs it at 0x009C6A88, which
// video/framepass.cpp calls as the luma combine.

namespace nfs::video {

// 0x008128FE, 192 bytes. Filters a plane of `rows` rows of `width` bytes
// from `source` to `target`, both stepping by `pitch`. The first row is
// copied as it is (`rep movsd` then `rep movsb`); with more than two rows
// (`dec; cmp eax,1; jle` past the loop), each of the rows - 2 middle ones
// is (above + 2 * row + below + 2) >> 2 per byte: `movq` eight bytes of
// each, widened with zero (`punpcklbw`), the eight words of 2 at 0x0090B390
// added (`paddw` from memory), the middle one shifted left once, the sum
// shifted right arithmetically by 2 and packed back with unsigned
// saturation (`packuswb` against zero), eight bytes a turn, the first
// unconditional, then `cmp ecx,ebx; jl` (signed). The target row steps
// before each filtered row, the source row after. Last, the row after the
// last source row reached is copied to the row after the last target row
// reached (with two rows or fewer: row 1 to row 1). cdecl, five words,
// bare `ret`.
__attribute__((target("sse,sse2"))) void FilterRows_8128fe(
    const unsigned char* source, unsigned char* target, unsigned width,
    int rows, int pitch) {
    ::nfs::CopyBlock(target, source, width);
    int left = rows - 1;
    if (left > 1) {
        left -= 1;
        const __m128i zero = _mm_setzero_si128();
        const __m128i two =
            _mm_load_si128(reinterpret_cast<const __m128i*>(SimdFilterConstants().rowBlendRounding.words));
        do {
            target += pitch;
            const unsigned char* const above = source;
            const unsigned char* const middle = source + pitch;
            const unsigned char* const below = middle + pitch;
            int x = 0;
            do {
                __m128i sum = _mm_loadl_epi64(
                    reinterpret_cast<const __m128i*>(above + x));
                __m128i centre = _mm_loadl_epi64(
                    reinterpret_cast<const __m128i*>(middle + x));
                sum = _mm_unpacklo_epi8(sum, zero);
                __m128i under = _mm_loadl_epi64(
                    reinterpret_cast<const __m128i*>(below + x));
                centre = _mm_unpacklo_epi8(centre, zero);
                sum = _mm_add_epi16(sum, two);
                centre = _mm_slli_epi16(centre, 0x1);
                under = _mm_unpacklo_epi8(under, zero);
                sum = _mm_add_epi16(sum, centre);
                sum = _mm_add_epi16(sum, under);
                sum = _mm_srai_epi16(sum, 0x2);
                sum = _mm_packus_epi16(sum, zero);
                _mm_storel_epi64(reinterpret_cast<__m128i*>(target + x), sum);
                x += 0x8;
            } while (x < static_cast<int>(width));
            source += pitch;
        } while (--left != 0);
    }
    ::nfs::CopyBlock(target + pitch, source + pitch, width);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008128fe, nfs::video::FilterRows_8128fe);
NFS_DIAGNOSTIC_CODE(0x008128fe, nfs::video::FilterRows_8128fe);
