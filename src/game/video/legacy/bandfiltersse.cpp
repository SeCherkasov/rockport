#include <emmintrin.h>
#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"

// The SSE2 twin of the low-mode band filter (video/bandfilterlow.cpp,
// 0x0080200B). 0x00801939 (video/decoderroutines.cpp) stores it at
// 0x009C6AA4 when the probe reports SSE2; video/filterplane.cpp
// (0x0080399D) calls it through that word, cdecl with seven stack words.
// The body uses mm0..mm7 and never executes `emms`; the MMX state is left
// for the caller, as in the original.

namespace nfs::video {
namespace {

// An eight-byte load or store at any address (`movq` has no alignment).
typedef __m64 Unaligned64_810b38 __attribute__((aligned(1), may_alias));

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

__attribute__((target("mmx"))) inline __m64 Load64_810b38(const void* at) {
    return *static_cast<const Unaligned64_810b38*>(at);
}

__attribute__((target("mmx"))) inline void Store64_810b38(void* at,
                                                          __m64 value) {
    *static_cast<Unaligned64_810b38*>(at) = value;
}

__attribute__((target("sse2"))) inline __m128i Constant128_810b38(
    const Vp6WordLanes& lanes) {
    return _mm_load_si128(reinterpret_cast<const __m128i*>(lanes.words));
}

// Eight words: `mov WORD` of the threshold eight times into [ebp-0x20]
// and `movdqa` back (0x00810B9A..0x00810BBF).
__attribute__((target("sse2"))) inline __m128i Spread128_810b38(
    unsigned value) {
    return _mm_set1_epi16(static_cast<short>(value));
}

// The flatness limit: 3 (0x0090B320) times q times q, wrapping `pmullw`,
// then `psrlw 5` (0x00810BC4..0x00810BD4).
__attribute__((target("sse2"))) inline __m128i Limit_810b38(
    __m128i threshold) {
    __m128i limit = Constant128_810b38(SimdFilterConstants().bandFlatnessScale);
    limit = _mm_mullo_epi16(limit, threshold);
    limit = _mm_mullo_epi16(limit, threshold);
    return _mm_srli_epi16(limit, 5);
}

// Mask of the lanes where |a - b| < threshold: `psubusw` both ways, `por`,
// `psubw` the threshold, `psraw 15`.
__attribute__((target("sse2"))) inline __m128i Near_810b38(
    __m128i a, __m128i b, __m128i threshold) {
    __m128i distance = _mm_or_si128(_mm_subs_epu16(a, b),
                                    _mm_subs_epu16(b, a));
    distance = _mm_sub_epi16(distance, threshold);
    return _mm_srai_epi16(distance, 15);
}

// One output line: r + ((((line + acc) * 2 + extra) >> 4) - r) & mask,
// packed to bytes with unsigned saturation against zero.
__attribute__((target("sse2"))) inline __m128i Blend_810b38(
    __m128i sum, __m128i line, __m128i mask) {
    __m128i value = _mm_srai_epi16(sum, 4);
    value = _mm_sub_epi16(value, line);
    value = _mm_and_si128(value, mask);
    value = _mm_add_epi16(value, line);
    return _mm_packus_epi16(value, _mm_setzero_si128());
}

// The filter shared by both passes (0x00810C8F..0x00811094 and, identical
// but for where the eight answers go, 0x00811364..0x00811761). `rows` are
// ten lines of eight words, r0 = five lines before the edge through r9 =
// four lines after it; r1..r4 and r5..r8 are the two halves. For each half:
// s = sum of (r - 0x80), ss = sum of (r - 0x80)^2, the variance
// ss - (s >> 1) * ((s + 1) >> 1) (`psraw 1`, wrapping `pmullw`), stored in
// `upper`/`lower`. The mask: both variances non-negative and below `limit`
// (sign of v clear, sign of v - limit set: `pandn`, `pand`) and
// |r4 - r5| < q. The outer pads: p = |r1 - r0| < q ? r0 : r1,
// n = |r8 - r9| < q ? r9 : r8. acc = 3p + r1 + r2 + r3 + r4 + 4 (0x0090B330)
// then slides; the eight answers, in order, are lines r1..r8.
__attribute__((target("sse2"))) inline void Core_810b38(
    const __m128i* rows, __m128i threshold, __m128i limit, __m128i* upper,
    __m128i* lower, __m128i* out) {
    const __m128i centre =
        _mm_srli_epi16(_mm_slli_epi16(_mm_cmpeq_epi16(rows[0], rows[0]), 15),
                       8);
    __m128i a = _mm_sub_epi16(rows[1], centre);
    __m128i b = _mm_sub_epi16(rows[5], centre);
    __m128i sumUp = a;
    __m128i sumLo = b;
    __m128i squareUp = _mm_mullo_epi16(a, a);
    __m128i squareLo = _mm_mullo_epi16(b, b);
    for (int k = 2; k <= 4; ++k) {
        a = _mm_sub_epi16(rows[k], centre);
        b = _mm_sub_epi16(rows[k + 4], centre);
        sumUp = _mm_add_epi16(sumUp, a);
        sumLo = _mm_add_epi16(sumLo, b);
        squareUp = _mm_add_epi16(squareUp, _mm_mullo_epi16(a, a));
        squareLo = _mm_add_epi16(squareLo, _mm_mullo_epi16(b, b));
    }
    const __m128i one = _mm_srli_epi16(centre, 7);
    const __m128i varUp = _mm_sub_epi16(
        squareUp, _mm_mullo_epi16(_mm_srai_epi16(sumUp, 1),
                                  _mm_srai_epi16(_mm_add_epi16(sumUp, one),
                                                 1)));
    const __m128i varLo = _mm_sub_epi16(
        squareLo, _mm_mullo_epi16(_mm_srai_epi16(sumLo, 1),
                                  _mm_srai_epi16(_mm_add_epi16(sumLo, one),
                                                 1)));
    *upper = varUp;
    *lower = varLo;
    const __m128i flatUp =
        _mm_andnot_si128(_mm_srai_epi16(varUp, 15),
                         _mm_srai_epi16(_mm_sub_epi16(varUp, limit), 15));
    const __m128i flatLo =
        _mm_andnot_si128(_mm_srai_epi16(varLo, 15),
                         _mm_srai_epi16(_mm_sub_epi16(varLo, limit), 15));
    const __m128i mask =
        _mm_and_si128(Near_810b38(rows[4], rows[5], threshold),
                      _mm_and_si128(flatLo, flatUp));
    const __m128i nearFirst = Near_810b38(rows[1], rows[0], threshold);
    const __m128i p =
        _mm_or_si128(_mm_andnot_si128(nearFirst, rows[1]),
                     _mm_and_si128(nearFirst, rows[0]));
    const __m128i nearLast = Near_810b38(rows[8], rows[9], threshold);
    const __m128i n =
        _mm_or_si128(_mm_andnot_si128(nearLast, rows[8]),
                     _mm_and_si128(nearLast, rows[9]));

    // 0x00810E61..0x00810E8D.
    __m128i acc = _mm_add_epi16(_mm_add_epi16(p, p), p);
    acc = _mm_add_epi16(acc, rows[2]);
    acc = _mm_add_epi16(acc, rows[4]);
    acc = _mm_add_epi16(acc,
                        _mm_add_epi16(_mm_add_epi16(rows[1], rows[3]),
                                      Constant128_810b38(SimdFilterConstants().bandRounding)));
    __m128i sum;
    // r1, 0x00810E91..0x00810EBE.
    sum = _mm_slli_epi16(_mm_add_epi16(acc, rows[1]), 1);
    sum = _mm_add_epi16(_mm_sub_epi16(sum, rows[4]), rows[5]);
    out[0] = Blend_810b38(sum, rows[1], mask);
    // r2, 0x00810EC7..0x00810EFC.
    acc = _mm_add_epi16(_mm_sub_epi16(acc, p), rows[5]);
    sum = _mm_add_epi16(rows[2], acc);
    sum = _mm_add_epi16(sum, sum);
    sum = _mm_add_epi16(_mm_sub_epi16(sum, rows[5]), rows[6]);
    out[1] = Blend_810b38(sum, rows[2], mask);
    // r3, 0x00810F05..0x00810F3A.
    acc = _mm_add_epi16(_mm_sub_epi16(acc, p), rows[6]);
    sum = _mm_add_epi16(rows[3], acc);
    sum = _mm_add_epi16(sum, sum);
    sum = _mm_add_epi16(_mm_sub_epi16(sum, rows[6]), rows[7]);
    out[2] = Blend_810b38(sum, rows[3], mask);
    // r4, 0x00810F42..0x00810F83.
    acc = _mm_add_epi16(_mm_sub_epi16(acc, p), rows[7]);
    sum = _mm_add_epi16(rows[4], acc);
    sum = _mm_add_epi16(sum, sum);
    sum = _mm_add_epi16(sum, p);
    sum = _mm_sub_epi16(_mm_sub_epi16(sum, rows[1]), rows[7]);
    sum = _mm_add_epi16(sum, rows[8]);
    out[3] = Blend_810b38(sum, rows[4], mask);
    // r5, 0x00810F8C..0x00810FD4.
    acc = _mm_add_epi16(_mm_sub_epi16(acc, rows[1]), rows[8]);
    sum = _mm_add_epi16(rows[5], acc);
    sum = _mm_add_epi16(sum, sum);
    sum = _mm_add_epi16(sum, rows[1]);
    sum = _mm_sub_epi16(_mm_sub_epi16(sum, rows[2]), rows[8]);
    sum = _mm_add_epi16(sum, n);
    out[4] = Blend_810b38(sum, rows[5], mask);
    // r6..r8, 0x00810FDD..0x00811090: acc -= r(k-4), += n; the extra is
    // r(k-4) - r(k-3).
    for (int k = 6; k <= 8; ++k) {
        acc = _mm_add_epi16(_mm_sub_epi16(acc, rows[k - 4]), n);
        sum = _mm_add_epi16(rows[k], acc);
        sum = _mm_add_epi16(sum, sum);
        sum = _mm_add_epi16(sum, rows[k - 4]);
        sum = _mm_sub_epi16(sum, rows[k - 3]);
        out[k - 1] = Blend_810b38(sum, rows[k], mask);
    }
}

// The eight words of a variance, stored (`movdqa` to [ebp-0x40] or
// [ebp-0x30]), each read back zero-extended (`movzx`) and summed
// (0x008110A7..0x008110D6). The reads go through a volatile view so that
// they stay word loads and additions, as in the original.
__attribute__((target("sse2"))) inline unsigned Total_810b38(
    __m128i variance) {
    alignas(16) unsigned short words[8];
    _mm_store_si128(reinterpret_cast<__m128i*>(words), variance);
    const volatile unsigned short* const view = words;
    unsigned total = 0;
    for (int k = 0; k < 8; ++k) {
        total += view[k];
    }
    return total;
}

}  // namespace

// 0x00810B38, 3426 bytes. The SSE2 low-mode band filter, called with
// (context, source, target, stride, count, first, thresholds) like
// 0x0080200B. q is thresholds[[context+0x24][...]] and a block with
// q <= 3 (unsigned `jbe`) is not filtered.
// First pass (0x00810B7F..0x0081118D), blocks from `first` while below
// first + count (unsigned `jae`/`jb`), `source` and `target` stepping 8:
// q from entry block + count; with q <= 3 rows -4..3 of the eight columns
// are copied with `movq` (0x00811117..0x00811173); otherwise rows -5..4 of
// `source` are widened to words, the filter runs, its eight answers go to
// rows -4..3 of `target`, and the variances are added to
// [context+0x28][block] (upper) and [block + count] (lower).
// Second pass (0x00811193..0x0081188B), in place: the cursor is target
// after the first pass plus 8 - 8 * stride - 8 * count; blocks from
// `first` while below first + count - 1 (`dec`, unsigned `jb`), the cursor
// stepping 8: q from entry block + 1; with q <= 3 nothing happens;
// otherwise columns -5 and 4 of the eight rows are read byte by byte into
// words (0x00811208..0x00811225), columns -4..3 by `movq` rows and an MMX
// transposition, the filter runs, and its answers (columns -4..3) are moved
// to mm0..mm7 (`movdq2q`), transposed back with SSE2 and stored as rows
// 0..7; the variances go to [block] and [block + 1]. The pushes and pops
// of eax/ecx/edx/esi/edi around each block only save them. cdecl, seven
// stack words, bare `ret`. The vectorisers are off here: the original
// sums the variance words and fills the outer columns one word at a time,
// and GCC would otherwise rebuild both with extra SIMD code of its own.
__attribute__((target("mmx,sse,sse2"),
               optimize("no-tree-slp-vectorize", "no-tree-loop-vectorize")))
void FilterBand_810b38(
    void* context, const unsigned char* source, unsigned char* target,
    int stride, unsigned count, unsigned first, const int* thresholds) {
    const unsigned end = first + count;
    alignas(16) __m128i rows[10];
    alignas(16) __m128i answers[8];
    __m128i upper;
    __m128i lower;
    unsigned block = first;
    if (block < end) {
        do {
            const unsigned q = static_cast<unsigned>(thresholds[
                At<const int*>(context, 0x24)[block + count]]);
            if (q <= 3u) {
                // 0x00811117..0x00811173.
                const unsigned char* from = source - stride * 4;
                unsigned char* to = target - stride * 4;
                for (int line = 0; line < 8; ++line) {
                    Store64_810b38(to, Load64_810b38(from));
                    from += stride;
                    to += stride;
                }
            } else {
                const __m128i threshold = Spread128_810b38(q);
                const __m128i limit = Limit_810b38(threshold);
                const __m128i zero = _mm_setzero_si128();
                const unsigned char* line = source - stride * 5;
                for (int k = 0; k < 10; ++k) {
                    rows[k] = _mm_unpacklo_epi8(
                        _mm_loadl_epi64(
                            reinterpret_cast<const __m128i*>(line)),
                        zero);
                    line += stride;
                }
                Core_810b38(rows, threshold, limit, &upper, &lower,
                            answers);
                unsigned char* out = target - stride * 4;
                for (int k = 0; k < 8; ++k) {
                    _mm_storel_epi64(reinterpret_cast<__m128i*>(out),
                                     answers[k]);
                    out += stride;
                }
                int* const sums = At<int*>(context, 0x28);
                sums[block] += static_cast<int>(Total_810b38(upper));
                At<int*>(context, 0x28)[block + count] +=
                    static_cast<int>(Total_810b38(lower));
            }
            source += 8;
            target += 8;
            ++block;
        } while (block < end);
    }

    unsigned char* cursor = target + 8 - stride * 8 - count * 8;
    const unsigned last = end - 1u;
    for (block = first; block < last; ++block) {
        const unsigned q = static_cast<unsigned>(thresholds[
            At<const int*>(context, 0x24)[block + 1u]]);
        if (q > 3u) {
            const __m128i threshold = Spread128_810b38(q);
            alignas(16) unsigned short outer[2][8];
            const unsigned char* at = cursor + 4;
            for (int line = 0; line < 8; ++line) {
                outer[0][line] = at[-9];
                outer[1][line] = at[0];
                at += stride;
            }
            rows[0] = _mm_load_si128(reinterpret_cast<__m128i*>(outer[0]));
            rows[9] = _mm_load_si128(reinterpret_cast<__m128i*>(outer[1]));
            const __m128i limit = Limit_810b38(threshold);
            // 0x00811267..0x0081135D: two groups of four rows, each
            // transposed to eight columns of four words.
            const unsigned char* from = cursor - 4;
            __m64 columns[2][8];
            for (int half = 0; half < 2; ++half) {
                const __m64 r0 = Load64_810b38(from);
                const __m64 r1 = Load64_810b38(from + stride);
                const __m64 r2 = Load64_810b38(from + stride * 2);
                const __m64 r3 = Load64_810b38(from + stride * 3);
                from += stride * 4;
                const __m64 lo01 = _mm_unpacklo_pi8(r0, r1);
                const __m64 hi01 = _mm_unpackhi_pi8(r0, r1);
                const __m64 lo23 = _mm_unpacklo_pi8(r2, r3);
                const __m64 hi23 = _mm_unpackhi_pi8(r2, r3);
                const __m64 c01 = _mm_unpacklo_pi16(lo01, lo23);
                const __m64 c23 = _mm_unpackhi_pi16(lo01, lo23);
                const __m64 c45 = _mm_unpacklo_pi16(hi01, hi23);
                const __m64 c67 = _mm_unpackhi_pi16(hi01, hi23);
                const __m64 zero = _mm_setzero_si64();
                columns[half][0] = _mm_unpacklo_pi8(c01, zero);
                columns[half][1] = _mm_unpackhi_pi8(c01, zero);
                columns[half][2] = _mm_unpacklo_pi8(c23, zero);
                columns[half][3] = _mm_unpackhi_pi8(c23, zero);
                columns[half][4] = _mm_unpacklo_pi8(c45, zero);
                columns[half][5] = _mm_unpackhi_pi8(c45, zero);
                columns[half][6] = _mm_unpacklo_pi8(c67, zero);
                columns[half][7] = _mm_unpackhi_pi8(c67, zero);
            }
            for (int k = 0; k < 8; ++k) {
                rows[k + 1] =
                    _mm_unpacklo_epi64(_mm_movpi64_epi64(columns[0][k]),
                                       _mm_movpi64_epi64(columns[1][k]));
            }
            Core_810b38(rows, threshold, limit, &upper, &lower, answers);
            // 0x00811765..0x008117FD.
            __m64 packed[8];
            for (int k = 0; k < 8; ++k) {
                packed[k] = _mm_movepi64_pi64(answers[k]);
            }
            const __m128i b01 = _mm_unpacklo_epi8(
                _mm_movpi64_epi64(packed[0]), _mm_movpi64_epi64(packed[1]));
            const __m128i b23 = _mm_unpacklo_epi8(
                _mm_movpi64_epi64(packed[2]), _mm_movpi64_epi64(packed[3]));
            const __m128i w03 = _mm_unpacklo_epi16(b01, b23);
            const __m128i w47 = _mm_unpackhi_epi16(b01, b23);
            const __m128i b45 = _mm_unpacklo_epi8(
                _mm_movpi64_epi64(packed[4]), _mm_movpi64_epi64(packed[5]));
            const __m128i b67 = _mm_unpacklo_epi8(
                _mm_movpi64_epi64(packed[6]), _mm_movpi64_epi64(packed[7]));
            const __m128i v03 = _mm_unpacklo_epi16(b45, b67);
            const __m128i v47 = _mm_unpackhi_epi16(b45, b67);
            const __m128i rows01 = _mm_unpacklo_epi32(w03, v03);
            const __m128i rows23 = _mm_unpackhi_epi32(w03, v03);
            const __m128i rows45 = _mm_unpacklo_epi32(w47, v47);
            const __m128i rows67 = _mm_unpackhi_epi32(w47, v47);
            unsigned char* const to = cursor - 4;
            _mm_storel_epi64(reinterpret_cast<__m128i*>(to), rows01);
            _mm_storel_epi64(reinterpret_cast<__m128i*>(to + stride),
                             _mm_srli_si128(rows01, 8));
            _mm_storel_epi64(reinterpret_cast<__m128i*>(to + stride * 2),
                             rows23);
            _mm_storel_epi64(reinterpret_cast<__m128i*>(to + stride * 3),
                             _mm_srli_si128(rows23, 8));
            _mm_storel_epi64(reinterpret_cast<__m128i*>(to + stride * 4),
                             rows45);
            _mm_storel_epi64(reinterpret_cast<__m128i*>(to + stride * 6),
                             rows67);
            _mm_storel_epi64(reinterpret_cast<__m128i*>(to + stride * 5),
                             _mm_srli_si128(rows45, 8));
            _mm_storel_epi64(reinterpret_cast<__m128i*>(to + stride * 7),
                             _mm_srli_si128(rows67, 8));
            int* const sums = At<int*>(context, 0x28);
            sums[block] += static_cast<int>(Total_810b38(upper));
            At<int*>(context, 0x28)[block + 1u] +=
                static_cast<int>(Total_810b38(lower));
        }
        cursor += 8;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00810b38, nfs::video::FilterBand_810b38);
NFS_DIAGNOSTIC_CODE(0x00810b38, nfs::video::FilterBand_810b38);
