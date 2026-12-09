#include <emmintrin.h>
#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"

// The SSE2 twin of the high-mode band filter (video/bandfilterhigh.cpp,
// 0x00802BEC). 0x00801939 (video/decoderroutines.cpp) stores it at
// 0x009C6AB0 when the probe reports SSE2; video/filterplane.cpp
// (0x0080399D) calls it through that word, cdecl with seven stack words.
// It sits next to the low-mode twin 0x00810B38 (video/bandfiltersse.cpp)
// and repeats its filter core; what is new is the correction of the two
// edge lines taken when a line is not flat. The body uses MMX registers
// (mm5 in the first pass, mm0..mm7 in the second) and never executes
// `emms`; the MMX state is left for the caller, as in the original.

namespace nfs::video {
namespace {

// An eight-byte load or store at any address (`movq` has no alignment).
typedef __m64 Unaligned64_81189a __attribute__((aligned(1), may_alias));

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

__attribute__((target("mmx"))) inline __m64 Load64_81189a(const void* at) {
    return *static_cast<const Unaligned64_81189a*>(at);
}

__attribute__((target("sse2"))) inline __m128i Constant128_81189a(
    const Vp6WordLanes& lanes) {
    return _mm_load_si128(reinterpret_cast<const __m128i*>(lanes.words));
}

// Eight words: `mov WORD` of the value eight times and `movdqa` back.
__attribute__((target("sse2"))) inline __m128i Spread128_81189a(
    unsigned value) {
    return _mm_set1_epi16(static_cast<short>(value));
}

// Mask of the lanes where |a - b| < threshold: `psubusw` both ways, `por`,
// `psubw` the threshold, `psraw 15`.
__attribute__((target("sse2"))) inline __m128i Near_81189a(
    __m128i a, __m128i b, __m128i threshold) {
    __m128i distance = _mm_or_si128(_mm_subs_epu16(a, b),
                                    _mm_subs_epu16(b, a));
    distance = _mm_sub_epi16(distance, threshold);
    return _mm_srai_epi16(distance, 15);
}

// One output line: line + ((sum >> 4) - line) & mask, packed to bytes with
// unsigned saturation against zero.
__attribute__((target("sse2"))) inline __m128i Blend_81189a(
    __m128i sum, __m128i line, __m128i mask) {
    __m128i value = _mm_srai_epi16(sum, 4);
    value = _mm_sub_epi16(value, line);
    value = _mm_and_si128(value, mask);
    value = _mm_add_epi16(value, line);
    return _mm_packus_epi16(value, _mm_setzero_si128());
}

// The filter shared by both passes (0x00811A2D..0x00811EF3 and, identical
// but for where the eight answers go, 0x0081211E..0x008125DC). `rows` are
// ten lines of eight words, r0 = five lines before the edge through r9 =
// four lines after it. The variances of r1..r4 and r5..r8 (sums of
// (r - 0x80) and of its square, ss - (s >> 1) * ((s + 1) >> 1), wrapping)
// go to `upper`/`lower`; the mask is both variances non-negative and below
// `limit` and |r4 - r5| < q.
// New against 0x00810B38 (0x00811B8D..0x00811C33): the correction of r4
// and r5. d = (r3 - r6 + 4 + 3 * (r5 - r4)) >> 3 (arithmetic); with
// c = `correction`, the step is c - |c - |d|| (unsigned saturating, the
// absolute values through `psubsw`) carrying the sign of d (sign | 1 from
// 0x0090B380, `pmullw`); r4 + step and r5 - step are clamped to bytes
// (`packuswb`) and widened again. Where the mask is clear these two take
// the place of r4 and r5 as the lines kept.
// The outer pads: p = |r1 - r0| < q ? r0 : r1, n = |r8 - r9| < q ? r9 : r8.
// acc = 3p + r2 + r4 + (r1 + r3 + 4) then slides; the eight answers, in
// order, are lines r1..r8.
__attribute__((target("sse2"))) inline void Core_81189a(
    const __m128i* rows, __m128i threshold, __m128i limit,
    __m128i correction, __m128i* upper, __m128i* lower, __m128i* out) {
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
        _mm_and_si128(Near_81189a(rows[4], rows[5], threshold),
                      _mm_and_si128(flatLo, flatUp));

    // 0x00811B8D..0x00811C33: the corrected edge lines.
    const __m128i across = _mm_sub_epi16(rows[5], rows[4]);
    __m128i d = _mm_sub_epi16(rows[3], rows[6]);
    d = _mm_add_epi16(d, Constant128_81189a(SimdFilterConstants().bandRounding));
    d = _mm_add_epi16(d, _mm_add_epi16(across, _mm_add_epi16(across,
                                                             across)));
    d = _mm_srai_epi16(d, 3);
    const __m128i signD = _mm_srai_epi16(d, 15);
    const __m128i sizeD = _mm_subs_epi16(_mm_xor_si128(d, signD), signD);
    const __m128i unit =
        _mm_or_si128(signD, Constant128_81189a(SimdFilterConstants().bandSignMask));
    const __m128i room = _mm_sub_epi16(correction, sizeD);
    const __m128i signRoom = _mm_srai_epi16(room, 15);
    const __m128i sizeRoom =
        _mm_subs_epi16(_mm_xor_si128(room, signRoom), signRoom);
    const __m128i step =
        _mm_mullo_epi16(_mm_subs_epu16(correction, sizeRoom), unit);
    const __m128i zero = _mm_setzero_si128();
    __m128i raised = _mm_add_epi16(rows[4], step);
    __m128i lowered = _mm_sub_epi16(rows[5], step);
    raised = _mm_unpacklo_epi8(_mm_packus_epi16(raised, raised), zero);
    lowered = _mm_unpacklo_epi8(_mm_packus_epi16(lowered, lowered), zero);

    const __m128i nearFirst = Near_81189a(rows[1], rows[0], threshold);
    const __m128i p =
        _mm_or_si128(_mm_andnot_si128(nearFirst, rows[1]),
                     _mm_and_si128(nearFirst, rows[0]));
    const __m128i nearLast = Near_81189a(rows[8], rows[9], threshold);
    const __m128i n =
        _mm_or_si128(_mm_andnot_si128(nearLast, rows[8]),
                     _mm_and_si128(nearLast, rows[9]));

    // 0x00811CB4..0x00811CDC.
    __m128i acc = _mm_add_epi16(_mm_add_epi16(p, p), p);
    acc = _mm_add_epi16(acc, rows[2]);
    acc = _mm_add_epi16(acc, rows[4]);
    acc = _mm_add_epi16(acc,
                        _mm_add_epi16(_mm_add_epi16(rows[1], rows[3]),
                                      Constant128_81189a(SimdFilterConstants().bandRounding)));
    __m128i sum;
    // r1, 0x00811CE0..0x00811D11.
    sum = _mm_slli_epi16(_mm_add_epi16(acc, rows[1]), 1);
    sum = _mm_add_epi16(_mm_sub_epi16(sum, rows[4]), rows[5]);
    out[0] = Blend_81189a(sum, rows[1], mask);
    // r2, 0x00811D16..0x00811D4F.
    acc = _mm_add_epi16(_mm_sub_epi16(acc, p), rows[5]);
    sum = _mm_add_epi16(rows[2], acc);
    sum = _mm_add_epi16(sum, sum);
    sum = _mm_add_epi16(_mm_sub_epi16(sum, rows[5]), rows[6]);
    out[1] = Blend_81189a(sum, rows[2], mask);
    // r3, 0x00811D54..0x00811D8D.
    acc = _mm_add_epi16(_mm_sub_epi16(acc, p), rows[6]);
    sum = _mm_add_epi16(rows[3], acc);
    sum = _mm_add_epi16(sum, sum);
    sum = _mm_add_epi16(_mm_sub_epi16(sum, rows[6]), rows[7]);
    out[2] = Blend_81189a(sum, rows[3], mask);
    // r4, 0x00811D91..0x00811DDE: the line kept is the corrected r4.
    acc = _mm_add_epi16(_mm_sub_epi16(acc, p), rows[7]);
    sum = _mm_add_epi16(rows[4], acc);
    sum = _mm_add_epi16(sum, sum);
    sum = _mm_add_epi16(sum, p);
    sum = _mm_sub_epi16(_mm_sub_epi16(sum, rows[1]), rows[7]);
    sum = _mm_add_epi16(sum, rows[8]);
    out[3] = Blend_81189a(sum, raised, mask);
    // r5, 0x00811DE3..0x00811E37: the line kept is the corrected r5.
    acc = _mm_add_epi16(_mm_sub_epi16(acc, rows[1]), rows[8]);
    sum = _mm_add_epi16(rows[5], acc);
    sum = _mm_add_epi16(sum, sum);
    sum = _mm_add_epi16(sum, rows[1]);
    sum = _mm_sub_epi16(_mm_sub_epi16(sum, rows[2]), rows[8]);
    sum = _mm_add_epi16(sum, n);
    out[4] = Blend_81189a(sum, lowered, mask);
    // r6..r8, 0x00811E3C..0x00811EF3: acc -= r(k-4), += n; the extra is
    // r(k-4) - r(k-3).
    for (int k = 6; k <= 8; ++k) {
        acc = _mm_add_epi16(_mm_sub_epi16(acc, rows[k - 4]), n);
        sum = _mm_add_epi16(rows[k], acc);
        sum = _mm_add_epi16(sum, sum);
        sum = _mm_add_epi16(sum, rows[k - 4]);
        sum = _mm_sub_epi16(sum, rows[k - 3]);
        out[k - 1] = Blend_81189a(sum, rows[k], mask);
    }
}

// The eight words of a variance, stored (`movdqa` to [ebp-0x40] or
// [ebp-0x30]), each read back zero-extended (`movzx`) and summed
// (0x00811EFD..0x00811F71). The reads go through a volatile view so that
// they stay word loads and additions, as in the original.
__attribute__((target("sse2"))) inline unsigned Total_81189a(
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

// 0x0081189A, 3717 bytes. The SSE2 high-mode band filter, called with
// (context, source, target, stride, count, first, thresholds) like
// 0x00802BEC. The correction limit c is the word
// [0x009C67EC][[context+0x0C]] (0x008118B7..0x008118E5). Blocks from
// `first` while below first + count (unsigned `jae`/`jb`), `source` and
// `target` stepping 8 (0x008126F4..0x00812710); every block runs both
// passes below, with no threshold test of its own.
// First pass, the horizontal edge (0x0081191F..0x00811F71): q from entry
// block + count, spread with MMX (`movd`/`punpcklwd`/`punpckldq`/
// `movq2dq`/`punpcklqdq`); the flatness limit 3 * q * q (`pcmpeqw`,
// `psrlw 14`, wrapping `pmullw`) shifted `psraw 5`; rows -5..4 of
// `source` are widened to words, the filter runs, its eight answers go to
// rows -4..3 of `target`, and the variances are added to
// [context+0x28][block] (upper) and [block + count] (lower).
// Second pass, the vertical edge on the left of the block in the band
// above (0x00811F82..0x008126F2), skipped for the first block (`je` at
// 0x00811F7C): the cursor is target - 8 * stride; q from entry block,
// spread through memory; the limit 3 (0x0090B320) * q * q with `psrlw 5`;
// columns -5 and 4 of the eight rows are read byte by byte into words,
// columns -4..3 by `movq` rows and an MMX transposition, the filter runs,
// and its answers are moved to mm0..mm7 (`movdq2q`), transposed back with
// SSE2 and stored as rows 0..7; the variances go to [block - 1] and
// [block]. The pushes and pops of eax/ecx/edx/esi/edi around each pass
// only save them. cdecl, seven stack words, bare `ret`. The vectorisers are
// off here: the original sums the variance words and fills the outer
// columns one word at a time.
__attribute__((target("mmx,sse,sse2"),
               optimize("no-tree-slp-vectorize", "no-tree-loop-vectorize")))
void FilterBand_81189a(
    void* context, const unsigned char* source, unsigned char* target,
    int stride, unsigned count, unsigned first, const int* thresholds) {
    const __m128i correction = Spread128_81189a(static_cast<unsigned>(
        Global<const int*>(NFS_AT(bss_009C67EC))[At<int>(context, 0x0c)]));
    const unsigned end = count + first;
    alignas(16) __m128i rows[10];
    alignas(16) __m128i answers[8];
    __m128i upper;
    __m128i lower;
    unsigned block = first;
    if (block >= end) {
        return;
    }
    do {
        // 0x0081191F..0x008119A2: q and the limit.
        const unsigned q = static_cast<unsigned>(thresholds[
            At<const int*>(context, 0x24)[block + count]]);
        __m64 spread = _mm_cvtsi32_si64(static_cast<int>(q));
        spread = _mm_unpacklo_pi16(spread, spread);
        spread = _mm_unpacklo_pi32(spread, spread);
        __m128i threshold = _mm_movpi64_epi64(spread);
        threshold = _mm_unpacklo_epi64(threshold, threshold);
        __m128i limit = _mm_srli_epi16(
            _mm_cmpeq_epi16(threshold, threshold), 14);
        limit = _mm_mullo_epi16(limit, threshold);
        limit = _mm_mullo_epi16(limit, threshold);
        limit = _mm_srai_epi16(limit, 5);

        // 0x00811999..0x00811A25.
        const __m128i zero = _mm_setzero_si128();
        const unsigned char* line = source - stride * 5;
        for (int k = 0; k < 10; ++k) {
            rows[k] = _mm_unpacklo_epi8(
                _mm_loadl_epi64(reinterpret_cast<const __m128i*>(line)),
                zero);
            line += stride;
        }
        Core_81189a(rows, threshold, limit, correction, &upper, &lower,
                    answers);
        unsigned char* out = target - stride * 4;
        for (int k = 0; k < 8; ++k) {
            _mm_storel_epi64(reinterpret_cast<__m128i*>(out), answers[k]);
            out += stride;
        }
        At<int*>(context, 0x28)[block] +=
            static_cast<int>(Total_81189a(upper));
        At<int*>(context, 0x28)[block + count] +=
            static_cast<int>(Total_81189a(lower));

        if (block != first) {
            unsigned char* const cursor = target - stride * 8;
            const unsigned q2 = static_cast<unsigned>(thresholds[
                At<const int*>(context, 0x24)[block]]);
            const __m128i threshold2 = Spread128_81189a(q2);

            // 0x00811FB7..0x00811FDC: the two outer columns.
            alignas(16) unsigned short outer[2][8];
            const unsigned char* at = cursor + 4;
            for (int row = 0; row < 8; ++row) {
                outer[0][row] = at[-9];
                outer[1][row] = at[0];
                at += stride;
            }
            rows[0] = _mm_load_si128(reinterpret_cast<__m128i*>(outer[0]));
            rows[9] = _mm_load_si128(reinterpret_cast<__m128i*>(outer[1]));

            // 0x00811FE3..0x00811FFD.
            __m128i limit2 = Constant128_81189a(SimdFilterConstants().bandFlatnessScale);
            limit2 = _mm_mullo_epi16(limit2, threshold2);
            limit2 = _mm_mullo_epi16(limit2, threshold2);
            limit2 = _mm_srli_epi16(limit2, 5);

            // 0x00812021..0x00812117: two groups of four rows, each
            // transposed to eight columns of four words.
            const unsigned char* from = cursor - 4;
            __m64 columns[2][8];
            for (int half = 0; half < 2; ++half) {
                const __m64 r0 = Load64_81189a(from);
                const __m64 r1 = Load64_81189a(from + stride);
                const __m64 r2 = Load64_81189a(from + stride * 2);
                const __m64 r3 = Load64_81189a(from + stride * 3);
                from += stride * 4;
                const __m64 lo01 = _mm_unpacklo_pi8(r0, r1);
                const __m64 hi01 = _mm_unpackhi_pi8(r0, r1);
                const __m64 lo23 = _mm_unpacklo_pi8(r2, r3);
                const __m64 hi23 = _mm_unpackhi_pi8(r2, r3);
                const __m64 c01 = _mm_unpacklo_pi16(lo01, lo23);
                const __m64 c23 = _mm_unpackhi_pi16(lo01, lo23);
                const __m64 c45 = _mm_unpacklo_pi16(hi01, hi23);
                const __m64 c67 = _mm_unpackhi_pi16(hi01, hi23);
                const __m64 none = _mm_setzero_si64();
                columns[half][0] = _mm_unpacklo_pi8(c01, none);
                columns[half][1] = _mm_unpackhi_pi8(c01, none);
                columns[half][2] = _mm_unpacklo_pi8(c23, none);
                columns[half][3] = _mm_unpackhi_pi8(c23, none);
                columns[half][4] = _mm_unpacklo_pi8(c45, none);
                columns[half][5] = _mm_unpackhi_pi8(c45, none);
                columns[half][6] = _mm_unpacklo_pi8(c67, none);
                columns[half][7] = _mm_unpackhi_pi8(c67, none);
            }
            for (int k = 0; k < 8; ++k) {
                rows[k + 1] =
                    _mm_unpacklo_epi64(_mm_movpi64_epi64(columns[0][k]),
                                       _mm_movpi64_epi64(columns[1][k]));
            }
            Core_81189a(rows, threshold2, limit2, correction, &upper,
                        &lower, answers);

            // 0x008125E0..0x00812678.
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

            // 0x00812682..0x008126F2.
            At<int*>(context, 0x28)[block - 1u] +=
                static_cast<int>(Total_81189a(upper));
            At<int*>(context, 0x28)[block] +=
                static_cast<int>(Total_81189a(lower));
        }
        source += 8;
        target += 8;
        ++block;
    } while (block < end);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0081189a, nfs::video::FilterBand_81189a);
NFS_DIAGNOSTIC_CODE(0x0081189a, nfs::video::FilterBand_81189a);
