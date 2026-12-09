#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// The MMX twins of the two band filters: 0x00808F3E of the low-mode one
// (video/bandfilterlow.cpp, 0x0080200B; SSE2 form video/bandfiltersse.cpp,
// 0x00810B38) and 0x0080A1E5 of the high-mode one
// (video/bandfilterhigh.cpp, 0x00802BEC; SSE2 form
// video/bandfilterhighsse.cpp, 0x0081189A). Belongs next to those files.
// 0x00801939 (video/decoderroutines.cpp) stores them at 0x009C6AA4 and
// 0x009C6AB0 in its middle family; video/filterplane.cpp (0x0080399D)
// calls them through those words, cdecl with seven stack words.
//
// Both bodies align their frame (`push ebx; mov ebx,esp; and esp,-16`)
// and read the arguments through ebx; the aligned locals are the scratch
// below. An MMX register holds four words, so every line of eight pixels
// is two halves, the left one (columns or lines 0..3) at +0 of a 16-byte
// slot and the right one at +8, and the filter core runs once per half:
// the variances of both halves first, then the eight answers of the left
// half and of the right. Every arithmetic instruction below is one of the
// original's; saturating (`psubusw`, `packuswb`) exactly where it has
// them. Neither body executes `emms`: the MMX state is left to the
// caller, as in the original. The pushes and pops of eax/ebp/ecx/edx/
// esi/edi around each block only save them.

namespace nfs::video {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

__attribute__((target("mmx"))) inline void Store64_808f3e(void* at,
                                                          __m64 value) {
    *static_cast<__m64*>(at) = value;
}

// A value GCC must not look through: nothing is emitted.
__attribute__((target("mmx"))) inline __m64 Keep_808f3e(__m64 value) {
    __asm__("" : "+y"(value));
    return value;
}

// `pxor r,r`, each call its own, as each `pxor r,r` of the original is
// (0x00808FE3, 0x00809941; in 0x0080A1E5 also one per correction).
// Written out, or GCC loads the zero from a constant of its own.
__attribute__((target("mmx"))) inline __m64 Zero_808f3e() {
    __m64 value;
    __asm__ volatile("pxor %0,%0" : "=y"(value));
    return value;
}

// An eight-byte load of image rows (`movq`, no alignment needed). GCC
// takes some of them through two general registers and the stack; the
// bytes are the same.
__attribute__((target("mmx"))) inline __m64 Load64_808f3e(const void* at) {
    return *static_cast<const __m64*>(at);
}

// The four words of the table at `address` (0x0090B220: threes,
// 0x0090B230: fours), read as a memory operand.
__attribute__((target("mmx"))) inline __m64 Constant64_808f3e(
    unsigned address) {
    return *reinterpret_cast<const __m64*>(address);
}

// Four words of q: `mov WORD` of the low half of q four times into
// [ebp-0x60] and `movq` back (0x00808FA0..0x00808FB6).
__attribute__((target("mmx"))) inline __m64 Spread64_808f3e(unsigned q) {
    alignas(8) unsigned short words[4];
    volatile unsigned short* const view = words;
    view[0] = static_cast<unsigned short>(q);
    view[1] = static_cast<unsigned short>(q);
    view[2] = static_cast<unsigned short>(q);
    view[3] = static_cast<unsigned short>(q);
    return *reinterpret_cast<const __m64*>(words);
}

// The flatness limit: 3 (0x0090B220) times q times q, wrapping `pmullw`,
// then `psrlw 5` (0x00808FB6..0x00808FCB).
__attribute__((target("mmx"))) inline __m64 Limit64_808f3e(__m64 q) {
    __m64 limit = Constant64_808f3e(NFS_AT(data_0090B220));
    limit = _mm_mullo_pi16(limit, q);
    limit = _mm_mullo_pi16(limit, q);
    return _mm_srli_pi16(limit, 5);
}

// Mask of the lanes where |a - b| < q: `psubusw` both ways, `por`,
// `psubw` q, `psraw 15`.
__attribute__((target("mmx"))) inline __m64 Near64_808f3e(__m64 a, __m64 b,
                                                          __m64 q) {
    __m64 distance = _mm_or_si64(_mm_subs_pu16(a, b), _mm_subs_pu16(b, a));
    distance = _mm_sub_pi16(distance, q);
    return _mm_srai_pi16(distance, 15);
}

// `far` where the mask is set, `own` elsewhere (`pand`, `pandn`, `por`).
__attribute__((target("mmx"))) inline __m64 Pick64_808f3e(__m64 mask,
                                                          __m64 far,
                                                          __m64 own) {
    return _mm_or_si64(_mm_andnot_si64(mask, own), _mm_and_si64(mask, far));
}

// One answer: line + ((sum >> 4) - line) & mask, all wrapping words.
__attribute__((target("mmx"))) inline __m64 Blend64_808f3e(__m64 sum,
                                                           __m64 line,
                                                           __m64 mask) {
    __m64 value = _mm_srai_pi16(sum, 4);
    value = _mm_sub_pi16(value, line);
    value = _mm_and_si64(value, mask);
    return _mm_add_pi16(value, line);
}

// The ten lines of the filter, r0 = five lines before the edge through
// r9 = four after it, each as two halves of four words ([ebp-0x1A0], 16
// bytes a line), and the eight answers ([ebp-0x100]).
struct Lines_808f3e {
    __m64 row[10][2];
};

struct Answers_808f3e {
    __m64 row[8][2];
};

// The first part of the core for one half (0x008090D6..0x008091D5 for
// the left, 0x008091DB..0x008092D7 for the right): with a = r - 0x80
// (`centre`, built by `pcmpeqw`, `psllw 15`, `psrlw 8`) over r1..r4 and
// b over r5..r8, s = sum, ss = sum of squares (wrapping `pmullw`), the
// variances ss - (s >> 1) * ((s + 1) >> 1) (the one from `psrlw 7` of the
// centre) go to `upper` and `lower`; the answer is the mask: both
// variances non-negative and below `limit` (`pandn`, `pand`) and
// |r4 - r5| < q.
__attribute__((target("mmx"))) inline __m64 Variance64_808f3e(
    const Lines_808f3e& lines, int half, __m64 centre, __m64 q,
    __m64 limit, __m64* upper, __m64* lower) {
    __m64 a = _mm_sub_pi16(lines.row[1][half], centre);
    __m64 b = _mm_sub_pi16(lines.row[5][half], centre);
    __m64 sumUp = a;
    __m64 sumLo = b;
    __m64 squareUp = _mm_mullo_pi16(a, a);
    __m64 squareLo = _mm_mullo_pi16(b, b);
    for (int k = 2; k <= 4; ++k) {
        a = _mm_sub_pi16(lines.row[k][half], centre);
        b = _mm_sub_pi16(lines.row[k + 4][half], centre);
        sumUp = _mm_add_pi16(sumUp, a);
        sumLo = _mm_add_pi16(sumLo, b);
        squareUp = _mm_add_pi16(squareUp, _mm_mullo_pi16(a, a));
        squareLo = _mm_add_pi16(squareLo, _mm_mullo_pi16(b, b));
    }
    const __m64 one = _mm_srli_pi16(centre, 7);
    const __m64 varUp = _mm_sub_pi16(
        squareUp,
        _mm_mullo_pi16(_mm_srai_pi16(sumUp, 1),
                       _mm_srai_pi16(_mm_add_pi16(sumUp, one), 1)));
    const __m64 varLo = _mm_sub_pi16(
        squareLo,
        _mm_mullo_pi16(_mm_srai_pi16(sumLo, 1),
                       _mm_srai_pi16(_mm_add_pi16(sumLo, one), 1)));
    *upper = varUp;
    *lower = varLo;
    const __m64 flatUp =
        _mm_andnot_si64(_mm_srai_pi16(varUp, 15),
                        _mm_srai_pi16(_mm_sub_pi16(varUp, limit), 15));
    const __m64 flatLo =
        _mm_andnot_si64(_mm_srai_pi16(varLo, 15),
                        _mm_srai_pi16(_mm_sub_pi16(varLo, limit), 15));
    return _mm_and_si64(
        Near64_808f3e(lines.row[4][half], lines.row[5][half], q),
        _mm_and_si64(flatLo, flatUp));
}

// The second part of the core for one half (0x008092DD..0x008094D3 for
// the left, 0x008094DD..0x008096D3 for the right). The outer pads:
// p = |r1 - r0| < q ? r0 : r1, n = |r8 - r9| < q ? r9 : r8.
// acc = 3p + r2 + r4 + (r1 + r3 + 4) then slides; the eight answers, in
// order, are lines r1..r8, each kept as it is where the mask is clear;
// `keep4` and `keep5` are the lines kept in place of r4 and r5 (r4 and r5
// themselves in 0x00808F3E, the corrected ones in 0x0080A1E5).
__attribute__((target("mmx"))) inline void Smooth64_808f3e(
    const Lines_808f3e& lines, int half, __m64 q, __m64 mask, __m64 keep4,
    __m64 keep5, Answers_808f3e* answers) {
    const __m64 r0 = lines.row[0][half];
    const __m64 r1 = lines.row[1][half];
    const __m64 r2 = lines.row[2][half];
    const __m64 r3 = lines.row[3][half];
    const __m64 r4 = lines.row[4][half];
    const __m64 r5 = lines.row[5][half];
    const __m64 r6 = lines.row[6][half];
    const __m64 r7 = lines.row[7][half];
    const __m64 r8 = lines.row[8][half];
    const __m64 r9 = lines.row[9][half];
    const __m64 p = Pick64_808f3e(Near64_808f3e(r1, r0, q), r0, r1);
    const __m64 n = Pick64_808f3e(Near64_808f3e(r8, r9, q), r9, r8);

    __m64 acc = _mm_add_pi16(_mm_add_pi16(p, p), p);
    acc = _mm_add_pi16(acc, r2);
    acc = _mm_add_pi16(acc, r4);
    acc = _mm_add_pi16(
        acc,
        _mm_add_pi16(_mm_add_pi16(r1, r3), Constant64_808f3e(NFS_AT(data_0090B230))));
    __m64 sum;
    // r1: (acc + r1) << 1, - r4 + r5.
    sum = _mm_slli_pi16(_mm_add_pi16(acc, r1), 1);
    sum = _mm_add_pi16(_mm_sub_pi16(sum, r4), r5);
    answers->row[0][half] = Blend64_808f3e(sum, r1, mask);
    // r2: acc - p + r5; 2 (r2 + acc) - r5 + r6.
    acc = _mm_add_pi16(_mm_sub_pi16(acc, p), r5);
    sum = _mm_add_pi16(r2, acc);
    sum = _mm_add_pi16(sum, sum);
    sum = _mm_add_pi16(_mm_sub_pi16(sum, r5), r6);
    answers->row[1][half] = Blend64_808f3e(sum, r2, mask);
    // r3: acc - p + r6; 2 (r3 + acc) - r6 + r7.
    acc = _mm_add_pi16(_mm_sub_pi16(acc, p), r6);
    sum = _mm_add_pi16(r3, acc);
    sum = _mm_add_pi16(sum, sum);
    sum = _mm_add_pi16(_mm_sub_pi16(sum, r6), r7);
    answers->row[2][half] = Blend64_808f3e(sum, r3, mask);
    // r4: acc - p + r7; 2 (r4 + acc) + p - r1 - r7 + r8.
    acc = _mm_add_pi16(_mm_sub_pi16(acc, p), r7);
    sum = _mm_add_pi16(r4, acc);
    sum = _mm_add_pi16(sum, sum);
    sum = _mm_add_pi16(sum, p);
    sum = _mm_sub_pi16(_mm_sub_pi16(sum, r1), r7);
    sum = _mm_add_pi16(sum, r8);
    answers->row[3][half] = Blend64_808f3e(sum, keep4, mask);
    // r5: acc - r1 + r8; 2 (r5 + acc) + r1 - r2 - r8 + n.
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r1), r8);
    sum = _mm_add_pi16(r5, acc);
    sum = _mm_add_pi16(sum, sum);
    sum = _mm_add_pi16(sum, r1);
    sum = _mm_sub_pi16(_mm_sub_pi16(sum, r2), r8);
    sum = _mm_add_pi16(sum, n);
    answers->row[4][half] = Blend64_808f3e(sum, keep5, mask);
    // r6..r8: acc - r(k-4) + n; 2 (rk + acc) + r(k-4) - r(k-3).
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r2), n);
    sum = _mm_add_pi16(r6, acc);
    sum = _mm_add_pi16(sum, sum);
    sum = _mm_sub_pi16(_mm_add_pi16(sum, r2), r3);
    answers->row[5][half] = Blend64_808f3e(sum, r6, mask);
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r3), n);
    sum = _mm_add_pi16(r7, acc);
    sum = _mm_add_pi16(sum, sum);
    sum = _mm_sub_pi16(_mm_add_pi16(sum, r3), r4);
    answers->row[6][half] = Blend64_808f3e(sum, r7, mask);
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r4), n);
    sum = _mm_add_pi16(r8, acc);
    sum = _mm_add_pi16(sum, sum);
    sum = _mm_sub_pi16(_mm_add_pi16(sum, r4), r5);
    answers->row[7][half] = Blend64_808f3e(sum, r8, mask);
}

// The whole core (0x008090CB..0x008096D3; 0x00809A08..0x0080A010 is the
// same code). The variances go to [ebp-0x50]/[ebp-0x20] (upper, left and
// right) and [ebp-0x40]/[ebp-0x30] (lower). The right half gets the
// centre through a barrier so that its `psrlw 7` stays its own, as in
// the original.
__attribute__((target("mmx"))) inline void Core64_808f3e(
    const Lines_808f3e& lines, __m64 q, __m64 limit, __m64* upper,
    __m64* lower, Answers_808f3e* answers) {
    // `pcmpeqw` of a register with itself: all ones. The second operand
    // goes through the barrier, or GCC folds the three instructions into
    // a constant of its own.
    const __m64 ones =
        _mm_cmpeq_pi16(lines.row[0][0], Keep_808f3e(lines.row[0][0]));
    const __m64 centre = _mm_srli_pi16(_mm_slli_pi16(ones, 15), 8);
    const __m64 maskLeft = Variance64_808f3e(lines, 0, centre, q, limit,
                                             &upper[0], &lower[0]);
    const __m64 maskRight = Variance64_808f3e(
        lines, 1, Keep_808f3e(centre), q, limit, &upper[1], &lower[1]);
    Smooth64_808f3e(lines, 0, q, maskLeft, lines.row[4][0], lines.row[5][0],
                    answers);
    Smooth64_808f3e(lines, 1, q, maskRight, lines.row[4][1],
                    lines.row[5][1], answers);
}

// The eight words of a variance (two halves), each read back
// zero-extended (`movzx`) and summed (0x00809757..0x008097C9). The reads
// go through a volatile view so that they stay word loads and additions.
__attribute__((target("mmx"))) inline unsigned Total64_808f3e(
    const __m64* variance) {
    alignas(8) unsigned short words[8];
    *reinterpret_cast<__m64*>(&words[0]) = variance[0];
    *reinterpret_cast<__m64*>(&words[4]) = variance[1];
    const volatile unsigned short* const view = words;
    unsigned total = 0;
    for (int k = 0; k < 8; ++k) {
        total += view[k];
    }
    return total;
}

// The answers of the first pass as bytes, left and right half together
// (`packuswb`), to the eight rows from `to` (0x008096DD..0x0080974C).
__attribute__((target("mmx"))) inline void PutRows64_808f3e(
    const Answers_808f3e& answers, unsigned char* to, int stride) {
    for (int k = 0; k < 8; ++k) {
        Store64_808f3e(to, _mm_packs_pu16(answers.row[k][0],
                                          answers.row[k][1]));
        to += stride;
    }
}

// Rows -5..4 of `from` widened to words against zero (`punpcklbw`,
// `punpckhbw` with mm7 from `pxor`; 0x00808FE3..0x008090C4).
__attribute__((target("mmx"))) inline void GetRows64_808f3e(
    const unsigned char* from, int stride, Lines_808f3e* lines) {
    const __m64 zero = Zero_808f3e();
    const unsigned char* line = from - stride * 5;
    for (int k = 0; k < 10; ++k) {
        const __m64 bytes = Load64_808f3e(line);
        lines->row[k][0] = _mm_unpacklo_pi8(bytes, zero);
        lines->row[k][1] = _mm_unpackhi_pi8(bytes, zero);
        line += stride;
    }
}

// Rows -4..3 copied as they are (0x008097D0..0x00809833), loads and
// stores in the original's order.
__attribute__((target("mmx"))) inline void CopyRows64_808f3e(
    const unsigned char* from, unsigned char* to, int stride) {
    from -= stride * 4;
    to -= stride * 4;
    Store64_808f3e(to, Load64_808f3e(from));
    Store64_808f3e(to + stride, Load64_808f3e(from + stride));
    Store64_808f3e(to + stride * 2, Load64_808f3e(from + stride * 2));
    Store64_808f3e(to + stride * 3, Load64_808f3e(from + stride * 3));
    const __m64 line4 = Load64_808f3e(from + stride * 4);
    const __m64 line5 = Load64_808f3e(from + stride * 5);
    Store64_808f3e(to + stride * 4, line4);
    const __m64 line6 = Load64_808f3e(from + stride * 6);
    Store64_808f3e(to + stride * 5, line5);
    Store64_808f3e(to + stride * 6, line6);
    Store64_808f3e(to + stride * 7, Load64_808f3e(from + stride * 7));
}

// The second pass reads the block on its side: columns -5 and 4 of the
// eight rows from `cursor` byte by byte into words (0x008098A9..0x008098D1,
// `movzx dx,BYTE`), columns -4..3 by `movq` rows and a transposition, four
// rows at a time, to eight columns of four words (0x0080990B..0x00809A01).
__attribute__((target("mmx"))) inline void GetColumns64_808f3e(
    const unsigned char* cursor, int stride, Lines_808f3e* lines) {
    alignas(8) unsigned short outer[2][8];
    const unsigned char* at = cursor + 4;
    for (int line = 0; line < 8; ++line) {
        outer[0][line] = at[-9];
        outer[1][line] = at[0];
        at += stride;
    }
    lines->row[0][0] = *reinterpret_cast<const __m64*>(&outer[0][0]);
    lines->row[0][1] = *reinterpret_cast<const __m64*>(&outer[0][4]);
    lines->row[9][0] = *reinterpret_cast<const __m64*>(&outer[1][0]);
    lines->row[9][1] = *reinterpret_cast<const __m64*>(&outer[1][4]);
    const __m64 zero = Zero_808f3e();
    const unsigned char* from = cursor - 4;
    for (int half = 0; half < 2; ++half) {
        const __m64 r0 = Load64_808f3e(from);
        const __m64 r1 = Load64_808f3e(from + stride);
        const __m64 r2 = Load64_808f3e(from + stride * 2);
        const __m64 r3 = Load64_808f3e(from + stride * 3);
        from += stride * 4;
        const __m64 lo01 = _mm_unpacklo_pi8(r0, r1);
        const __m64 hi01 = _mm_unpackhi_pi8(r0, r1);
        const __m64 lo23 = _mm_unpacklo_pi8(r2, r3);
        const __m64 hi23 = _mm_unpackhi_pi8(r2, r3);
        const __m64 c01 = _mm_unpacklo_pi16(lo01, lo23);
        const __m64 c23 = _mm_unpackhi_pi16(lo01, lo23);
        const __m64 c45 = _mm_unpacklo_pi16(hi01, hi23);
        const __m64 c67 = _mm_unpackhi_pi16(hi01, hi23);
        lines->row[1][half] = _mm_unpacklo_pi8(c01, zero);
        lines->row[2][half] = _mm_unpackhi_pi8(c01, zero);
        lines->row[3][half] = _mm_unpacklo_pi8(c23, zero);
        lines->row[4][half] = _mm_unpackhi_pi8(c23, zero);
        lines->row[5][half] = _mm_unpacklo_pi8(c45, zero);
        lines->row[6][half] = _mm_unpackhi_pi8(c45, zero);
        lines->row[7][half] = _mm_unpacklo_pi8(c67, zero);
        lines->row[8][half] = _mm_unpackhi_pi8(c67, zero);
    }
}

// The answers of the second pass back as rows (0x0080A014..0x0080A148):
// for each half (rows 0..3, then 4..7) the eight answer columns are
// transposed with `punpck[lh]wd` and `punpck[lh]dq` and each row packed
// from its two halves of four columns (`packuswb`), stored from
// cursor - 4.
__attribute__((target("mmx"))) inline void PutColumns64_808f3e(
    const Answers_808f3e& answers, unsigned char* cursor, int stride) {
    unsigned char* to = cursor - 4;
    for (int half = 0; half < 2; ++half) {
        const __m64 lo01 =
            _mm_unpacklo_pi16(answers.row[0][half], answers.row[1][half]);
        const __m64 hi01 =
            _mm_unpackhi_pi16(answers.row[0][half], answers.row[1][half]);
        const __m64 lo23 =
            _mm_unpacklo_pi16(answers.row[2][half], answers.row[3][half]);
        const __m64 hi23 =
            _mm_unpackhi_pi16(answers.row[2][half], answers.row[3][half]);
        const __m64 left0 = _mm_unpacklo_pi32(lo01, lo23);
        const __m64 left1 = _mm_unpackhi_pi32(lo01, lo23);
        const __m64 left2 = _mm_unpacklo_pi32(hi01, hi23);
        const __m64 left3 = _mm_unpackhi_pi32(hi01, hi23);
        const __m64 lo45 =
            _mm_unpacklo_pi16(answers.row[4][half], answers.row[5][half]);
        const __m64 hi45 =
            _mm_unpackhi_pi16(answers.row[4][half], answers.row[5][half]);
        const __m64 lo67 =
            _mm_unpacklo_pi16(answers.row[6][half], answers.row[7][half]);
        const __m64 hi67 =
            _mm_unpackhi_pi16(answers.row[6][half], answers.row[7][half]);
        const __m64 right0 = _mm_unpacklo_pi32(lo45, lo67);
        const __m64 right1 = _mm_unpackhi_pi32(lo45, lo67);
        const __m64 right2 = _mm_unpacklo_pi32(hi45, hi67);
        const __m64 right3 = _mm_unpackhi_pi32(hi45, hi67);
        Store64_808f3e(to, _mm_packs_pu16(left0, right0));
        Store64_808f3e(to + stride, _mm_packs_pu16(left1, right1));
        Store64_808f3e(to + stride * 2, _mm_packs_pu16(left2, right2));
        Store64_808f3e(to + stride * 3, _mm_packs_pu16(left3, right3));
        to += stride * 4;
    }
}

// 0x0080A1E5 from here on.

// Four words of the low half of q: `movd`, `punpcklwd`, `punpckldq`
// (0x0080A28F..0x0080A2A2, 0x0080AC49..0x0080AC58).
__attribute__((target("mmx"))) inline __m64 Broadcast64_80a1e5(unsigned q) {
    __m64 value = _mm_cvtsi32_si64(static_cast<int>(q));
    value = _mm_unpacklo_pi16(value, value);
    return _mm_unpacklo_pi32(value, value);
}

// The flatness limit of the first pass: the threes made in a register
// (`pcmpeqw`, `psrlw 14`), times q times q, wrapping `pmullw`, then
// `psrlw 5` (0x0080A28C..0x0080A2CE). The second operand of `pcmpeqw`
// goes through the barrier, or GCC folds the threes into a constant.
__attribute__((target("mmx"))) inline __m64 LimitOwn64_80a1e5(__m64 q) {
    const __m64 ones = _mm_cmpeq_pi16(q, Keep_808f3e(q));
    __m64 limit = _mm_srli_pi16(ones, 14);
    limit = _mm_mullo_pi16(limit, q);
    limit = _mm_mullo_pi16(limit, q);
    return _mm_srli_pi16(limit, 5);
}

// The corrected edge lines for one half (0x0080A5C9..0x0080A64B left,
// 0x0080A866..0x0080A8E8 right). d = (r3 - r6 + 4 + 3 * (r5 - r4)) >> 3
// (arithmetic); with c = `correction`, the step is c -us |c - |d||, the
// absolute values by `pxor` with the sign and `psubsw` of it, carrying
// the sign of d (sign | the ones of 0x0090B240, `pmullw`); r4 + step and
// r5 - step are clamped to bytes (`packuswb r,r`) and widened again
// against a fresh zero (`pxor mm6,mm6`).
__attribute__((target("mmx"))) inline void Correct64_80a1e5(
    const Lines_808f3e& lines, int half, __m64 correction, __m64* raised,
    __m64* lowered) {
    const __m64 r3 = lines.row[3][half];
    const __m64 r4 = lines.row[4][half];
    const __m64 r5 = lines.row[5][half];
    const __m64 r6 = lines.row[6][half];
    const __m64 across = _mm_sub_pi16(r5, r4);
    __m64 d = _mm_sub_pi16(r3, r6);
    d = _mm_add_pi16(d, Constant64_808f3e(NFS_AT(data_0090B230)));
    d = _mm_add_pi16(d, _mm_add_pi16(across, _mm_add_pi16(across, across)));
    d = _mm_srai_pi16(d, 3);
    const __m64 signD = _mm_srai_pi16(d, 15);
    const __m64 sizeD = _mm_subs_pi16(_mm_xor_si64(d, signD), signD);
    const __m64 unit = _mm_or_si64(signD, Constant64_808f3e(NFS_AT(data_0090B240)));
    const __m64 room = _mm_sub_pi16(correction, sizeD);
    const __m64 signRoom = _mm_srai_pi16(room, 15);
    const __m64 sizeRoom =
        _mm_subs_pi16(_mm_xor_si64(room, signRoom), signRoom);
    const __m64 step =
        _mm_mullo_pi16(_mm_subs_pu16(correction, sizeRoom), unit);
    const __m64 up = _mm_add_pi16(r4, step);
    const __m64 down = _mm_sub_pi16(r5, step);
    const __m64 zero = Zero_808f3e();
    *raised = _mm_unpacklo_pi8(_mm_packs_pu16(up, up), zero);
    *lowered = _mm_unpacklo_pi8(_mm_packs_pu16(down, down), zero);
}

// The core of 0x0080A1E5 (0x0080A3AB..0x0080AAF9; 0x0080AD8B..0x0080B4D9
// is the same code): the core of 0x00808F3E with r4 and r5 replaced, as
// the lines kept where the mask is clear, by the corrected ones. The
// variances go to [ebp-0x40]/[ebp-0x30] (upper, left and right) and
// [ebp-0x50]/[ebp-0x60] (lower).
__attribute__((target("mmx"))) inline void Core64_80a1e5(
    const Lines_808f3e& lines, __m64 q, __m64 limit, __m64 correction,
    __m64* upper, __m64* lower, Answers_808f3e* answers) {
    const __m64 ones =
        _mm_cmpeq_pi16(lines.row[0][0], Keep_808f3e(lines.row[0][0]));
    const __m64 centre = _mm_srli_pi16(_mm_slli_pi16(ones, 15), 8);
    const __m64 maskLeft = Variance64_808f3e(lines, 0, centre, q, limit,
                                             &upper[0], &lower[0]);
    const __m64 maskRight = Variance64_808f3e(
        lines, 1, Keep_808f3e(centre), q, limit, &upper[1], &lower[1]);
    __m64 raised;
    __m64 lowered;
    Correct64_80a1e5(lines, 0, correction, &raised, &lowered);
    Smooth64_808f3e(lines, 0, q, maskLeft, raised, lowered, answers);
    Correct64_80a1e5(lines, 1, correction, &raised, &lowered);
    Smooth64_808f3e(lines, 1, q, maskRight, raised, lowered, answers);
}

}  // namespace

// 0x00808F3E, 4775 bytes. The MMX low-mode band filter, called with
// (context, source, target, stride, count, first, thresholds) like
// 0x0080200B; the same work as the SSE2 form 0x00810B38, four words at a
// time. q is thresholds[[context+0x24][...]] and a block with q <= 3
// (unsigned `jbe`) is not filtered.
// First pass (0x00808F59..0x00809846): blocks from `first` while below
// first + count (unsigned `jae` at 0x00808F77, `jb` at 0x00809846),
// `source` and `target` stepping 8: q from entry block + count; with
// q <= 3 rows -4..3 are copied with `movq`; otherwise rows -5..4 of
// `source` are widened to words, the core runs, its answers go to rows
// -4..3 of `target`, and the variances are added to [context+0x28][block]
// (upper) and [block + count] (lower), the table pointer read again for
// the second.
// Second pass (0x0080984C..0x0080A1D6), in place: the cursor is target
// after the first pass plus 8 - 8 * stride - 8 * count; blocks from
// `first` while below first + count - 1 (`dec`, unsigned `jb`), the cursor
// stepping 8: q from entry block + 1; with q <= 3 nothing happens;
// otherwise the core runs on the columns and the variances go to [block]
// and [block + 1]. cdecl, seven stack words, bare `ret`. The vectorisers
// are off, as in the SSE2 twin: the original sums the variance words and
// fills the outer columns one word at a time.
__attribute__((target("mmx"),
               optimize("no-tree-slp-vectorize", "no-tree-loop-vectorize")))
void FilterBand_808f3e(void* context, const unsigned char* source,
                       unsigned char* target, int stride, unsigned count,
                       unsigned first, const int* thresholds) {
    const unsigned end = count + first;
    alignas(16) Lines_808f3e lines;
    alignas(16) Answers_808f3e answers;
    alignas(16) __m64 upper[2];
    alignas(16) __m64 lower[2];
    unsigned block = first;
    if (block < end) {
        do {
            const unsigned q = static_cast<unsigned>(thresholds[
                At<const int*>(context, 0x24)[block + count]]);
            if (q <= 3u) {
                CopyRows64_808f3e(source, target, stride);
            } else {
                const __m64 threshold = Spread64_808f3e(q);
                const __m64 limit = Limit64_808f3e(threshold);
                GetRows64_808f3e(source, stride, &lines);
                Core64_808f3e(lines, threshold, limit, upper, lower,
                              &answers);
                PutRows64_808f3e(answers, target - stride * 4, stride);
                At<int*>(context, 0x28)[block] +=
                    static_cast<int>(Total64_808f3e(upper));
                At<int*>(context, 0x28)[block + count] +=
                    static_cast<int>(Total64_808f3e(lower));
            }
            source += 8;
            target += 8;
            ++block;
        } while (block < end);
    }

    // 0x0080984C..0x00809873.
    unsigned char* cursor =
        target + (8 - stride * 8 - static_cast<int>(count * 8u));
    const unsigned last = end - 1u;
    for (block = first; block < last; ++block) {
        const unsigned q = static_cast<unsigned>(thresholds[
            At<const int*>(context, 0x24)[block + 1u]]);
        if (q > 3u) {
            const __m64 threshold = Spread64_808f3e(q);
            GetColumns64_808f3e(cursor, stride, &lines);
            const __m64 limit = Limit64_808f3e(threshold);
            Core64_808f3e(lines, threshold, limit, upper, lower, &answers);
            PutColumns64_808f3e(answers, cursor, stride);
            At<int*>(context, 0x28)[block] +=
                static_cast<int>(Total64_808f3e(upper));
            At<int*>(context, 0x28)[block + 1u] +=
                static_cast<int>(Total64_808f3e(lower));
        }
        cursor += 8;
    }
}

// 0x0080A1E5, 5337 bytes. The MMX high-mode band filter, called with
// (context, source, target, stride, count, first, thresholds) like
// 0x00802BEC; the same work as the SSE2 form 0x0081189A, four words at a
// time, save that both flatness limits here are shifted `psrlw`. The
// correction limit c is the low word of [0x009C67EC][[context+0x0C]],
// read before anything else (0x0080A200..0x0080A21E). Blocks from
// `first` while below first + count (unsigned `jae` at 0x0080A234, `jb`
// at 0x0080B6AF), `source` and `target` stepping 8; every block runs both
// passes below, with no threshold test of its own.
// First pass, the horizontal edge (0x0080A25D..0x0080ABF1): q from entry
// block + count; rows -5..4 of `source` are widened to words, the core
// runs, its answers go to rows -4..3 of `target`, and the variances are
// added to [context+0x28][block] (upper) and [block + count] (lower).
// Second pass, the vertical edge on the left of the block in the band
// above (0x0080AC05..0x0080B68E), skipped for the first block (`je` at
// 0x0080ABFF): the cursor is target - 8 * stride; q from entry block;
// the limit from the threes of 0x0090B220; the core runs on the columns
// as in 0x00808F3E and the variances go to [block - 1] and [block].
// cdecl, seven stack words, bare `ret`.
__attribute__((target("mmx"),
               optimize("no-tree-slp-vectorize", "no-tree-loop-vectorize")))
void FilterBand_80a1e5(void* context, const unsigned char* source,
                       unsigned char* target, int stride, unsigned count,
                       unsigned first, const int* thresholds) {
    const __m64 correction = Spread64_808f3e(static_cast<unsigned>(
        (*reinterpret_cast<const int* const*>(NFS_AT(bss_009C67EC)))[
            At<int>(context, 0x0c)]));
    const unsigned end = count + first;
    alignas(16) Lines_808f3e lines;
    alignas(16) Answers_808f3e answers;
    alignas(16) __m64 upper[2];
    alignas(16) __m64 lower[2];
    unsigned block = first;
    if (block >= end) {
        return;
    }
    do {
        const unsigned q = static_cast<unsigned>(thresholds[
            At<const int*>(context, 0x24)[block + count]]);
        const __m64 threshold = Broadcast64_80a1e5(q);
        const __m64 limit = LimitOwn64_80a1e5(threshold);
        GetRows64_808f3e(source, stride, &lines);
        Core64_80a1e5(lines, threshold, limit, correction, upper, lower,
                      &answers);
        PutRows64_808f3e(answers, target - stride * 4, stride);
        At<int*>(context, 0x28)[block] +=
            static_cast<int>(Total64_808f3e(upper));
        At<int*>(context, 0x28)[block + count] +=
            static_cast<int>(Total64_808f3e(lower));

        if (block != first) {
            unsigned char* const cursor = target - stride * 8;
            const unsigned q2 = static_cast<unsigned>(thresholds[
                At<const int*>(context, 0x24)[block]]);
            GetColumns64_808f3e(cursor, stride, &lines);
            const __m64 threshold2 = Broadcast64_80a1e5(q2);
            const __m64 limit2 = Limit64_808f3e(threshold2);
            Core64_80a1e5(lines, threshold2, limit2, correction, upper,
                          lower, &answers);
            PutColumns64_808f3e(answers, cursor, stride);
            At<int*>(context, 0x28)[block - 1u] +=
                static_cast<int>(Total64_808f3e(upper));
            At<int*>(context, 0x28)[block] +=
                static_cast<int>(Total64_808f3e(lower));
        }
        source += 8;
        target += 8;
        ++block;
    } while (block < end);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00808f3e, nfs::video::FilterBand_808f3e);
NFS_DIAGNOSTIC_CODE(0x00808f3e, nfs::video::FilterBand_808f3e);
NFS_BIND_CODE(0x0080a1e5, nfs::video::FilterBand_80a1e5);
NFS_DIAGNOSTIC_CODE(0x0080a1e5, nfs::video::FilterBand_80a1e5);
