#include <mmintrin.h>

#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/vp6/vp6_mmx_transform_constants.h"

// The MMX inverse transforms of the movie decoder; belongs next to
// video/inversetransform.cpp (0x008175A4, the plain form) and
// video/inversetransformsse2.cpp (0x008188CE and 0x00818DC7, the SSE2
// forms). 0x0080673D (video/blockroutines.cpp), in its middle family,
// fills the table 0x009C6840 with 0x008158F9 for entries 0..1,
// 0x0081603F for 2..10 and 0x0081594E for the rest, and the table
// 0x009C6960 with 0x008158F9, 0x0081523D and 0x008148F7; the upper family
// puts 0x0081523D and 0x008148F7 in 0x009C6960 too. 0x00816449 is not
// referenced anywhere in the image.
//
// The transforms take (coefficients, factors, output) -- 0x00816449 only
// (coefficients, output) -- cdecl, bare `ret`, and work on 8x8 words, a
// row per 16 bytes, in two halves of four words (`movq`). The table at
// 0x009C6480 (filled by 0x00806637, video/fillrecord.cpp) holds the four
// one-word masks at +0x00..+0x18, the seven multiplier rows at
// +0x20..+0x50 (`pmulhw`) and the words of 8 at +0x58 (the rounding of
// the second pass). `output` is the scratch between the steps, as in the
// original. Additions are wrapping (`paddw`, `psubw`) or saturating
// (`paddsw`, `psubsw`) exactly where the original has them; every
// arithmetic instruction below is one of the original's, and the
// barriers (Keep_81594e) hold values GCC would otherwise fold or share,
// so that the counts stay the same.
//
// Not reproduced: the six loads at the start of every body (`mov ecx,
// [edx]` .. `mov ebx,[edx+0x7C]`), which only touch the cache lines of
// `output` and are overwritten at once; and the saving of ecx and edx
// (`push edx; push ecx` .. `pop`): the same table slots hold 0x008158F9
// and the SSE2 forms, which clobber both, so no caller can rely on them.
// None executes `emms`.

namespace nfs::video {

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
constinit Vp6MmxTransformConstants detail::vp6MmxTransformConstants{};
#endif

namespace {

__attribute__((target("mmx"))) inline __m64 Get_81594e(const void* base,
                                                       int offset) {
    return *reinterpret_cast<const __m64*>(
        static_cast<const unsigned char*>(base) + offset);
}

__attribute__((target("mmx"))) inline void Put_81594e(void* base, int offset,
                                                      __m64 value) {
    *reinterpret_cast<__m64*>(static_cast<unsigned char*>(base) + offset) =
        value;
}

// A value GCC must not look through: nothing is emitted.
__attribute__((target("mmx"))) inline __m64 Keep_81594e(__m64 value) {
    __asm__("" : "+y"(value));
    return value;
}

// `pxor r,r`, kept as a register the arithmetic after it really reads;
// each call its own register, as each `pxor` of the original is.
__attribute__((target("mmx"))) inline __m64 Zero_81594e() {
    __m64 value = _mm_setzero_si64();
    __asm__ volatile("" : "+y"(value));
    return value;
}

// The table the original addresses through ecx (`lea ecx,ds:0x9C6480`).
inline const unsigned char* Table_81594e() {
    return ::nfs::Opaque(reinterpret_cast<const unsigned char*>(&MmxTransformConstants()));
}

// A product row of the dequantisation: coefficients times factors
// (`movq`, `pmullw`).
__attribute__((target("mmx"))) inline __m64 Product_81594e(
    const short* coefficients, const short* factors, int offset) {
    return _mm_mullo_pi16(Get_81594e(coefficients, offset),
                          Get_81594e(factors, offset));
}

// Where the pass finds row `r` (0..7) of the four columns it works on.
// The first pass over a half-block works on the eight qwords of that
// half, row r at +(r & 3) * 0x10 + (r >> 2) * 8; the second pass over a
// column half works down the block, row r at +r * 0x10.
template <bool kFirst, int kBase>
constexpr int Row_81594e(int r) {
    return kFirst ? kBase + (r & 3) * 0x10 + (r >> 2) * 8 : kBase + r * 0x10;
}

// The second pass's rounding and shift (`paddsw` of the words of 8 at
// +0x58, `psraw 4`).
template <bool kLast>
__attribute__((target("mmx"))) inline __m64 Round_81594e(
    __m64 value, const unsigned char* table) {
    return kLast ? _mm_adds_pi16(value, Get_81594e(table, 0x58)) : value;
}

template <bool kLast>
__attribute__((target("mmx"))) inline __m64 Shift_81594e(__m64 value) {
    return kLast ? _mm_srai_pi16(value, 0x4) : value;
}

// The end of the passes of 0x0081594E and 0x0081603F (0x00815B1F..
// 0x00815B51 first, 0x00815E4B..0x00815EBC second): the four butterflies
// giving rows 0..7 in m0..m7, all saturating. `m3` is the value the pass
// left in the row-2 slot.
template <bool kLast>
__attribute__((target("mmx"))) inline void Finish_81594e(
    const unsigned char* table, __m64& m0, __m64& m1, __m64& m2, __m64& m3,
    __m64& m4, __m64& m5, __m64& m6, __m64& m7) {
    m2 = Round_81594e<kLast>(_mm_subs_pi16(m2, m1), table);
    m1 = _mm_adds_pi16(m1, m1);
    m1 = _mm_adds_pi16(m1, m2);
    m4 = _mm_subs_pi16(m4, m7);
    m7 = _mm_adds_pi16(m7, m7);
    m7 = _mm_adds_pi16(m7, m4);
    m4 = Round_81594e<kLast>(_mm_subs_pi16(m4, m3), table);
    m3 = _mm_adds_pi16(m3, m3);
    m3 = _mm_adds_pi16(m3, m4);
    m6 = Round_81594e<kLast>(_mm_subs_pi16(m6, m5), table);
    m5 = _mm_adds_pi16(m5, m5);
    m5 = _mm_adds_pi16(m5, m6);
    m7 = Round_81594e<kLast>(_mm_subs_pi16(m7, m0), table);
    m0 = _mm_adds_pi16(m0, m0);
    m0 = _mm_adds_pi16(m0, m7);
    m0 = Shift_81594e<kLast>(m0);
    m1 = Shift_81594e<kLast>(m1);
    m2 = Shift_81594e<kLast>(m2);
    m3 = Shift_81594e<kLast>(m3);
    m4 = Shift_81594e<kLast>(m4);
    m5 = Shift_81594e<kLast>(m5);
    m6 = Shift_81594e<kLast>(m6);
    m7 = Shift_81594e<kLast>(m7);
}

// The stores of a second pass, in the original's order (0x00815E6A..
// 0x00815EC8): rows 2, 1, 4, 3, 6, 5, 7, 0.
template <int kHalf>
__attribute__((target("mmx"))) inline void PutRows_81594e(
    short* out, __m64 m0, __m64 m1, __m64 m2, __m64 m3, __m64 m4, __m64 m5,
    __m64 m6, __m64 m7) {
    Put_81594e(out, kHalf + 0x20, m2);
    Put_81594e(out, kHalf + 0x10, m1);
    Put_81594e(out, kHalf + 0x40, m4);
    Put_81594e(out, kHalf + 0x30, m3);
    Put_81594e(out, kHalf + 0x60, m6);
    Put_81594e(out, kHalf + 0x50, m5);
    Put_81594e(out, kHalf + 0x70, m7);
    Put_81594e(out, kHalf + 0x00, m0);
}

// The end of a first pass (0x00815B4D..0x00815BC1, the same in every
// body): rows 0..7 of four columns, m0..m7, stored transposed into the
// eight qwords of the half-block at `base` -- column c's rows 0..3 at
// +c * 0x10 and rows 4..7 at +c * 0x10 + 8 -- through two 4x4 word
// transposes (`punpck[lh]wd`, `punpck[lh]dq`). Rows 0 and 1 go through
// the slots +0x00 and +0x10 first and are read back, as in the original.
template <int kBase>
__attribute__((target("mmx"))) inline void Transpose_81594e(
    short* out, __m64 m0, __m64 m1, __m64 m2, __m64 m3, __m64 m4, __m64 m5,
    __m64 m6, __m64 m7) {
    Put_81594e(out, kBase + 0x10, m1);
    const __m64 low45 = _mm_unpacklo_pi16(m4, m5);
    Put_81594e(out, kBase + 0x00, m0);
    const __m64 high45 = _mm_unpackhi_pi16(m4, m5);
    const __m64 low67 = _mm_unpacklo_pi16(m6, m7);
    Put_81594e(out, kBase + 0x08, _mm_unpacklo_pi32(low45, low67));
    const __m64 high67 = _mm_unpackhi_pi16(m6, m7);
    Put_81594e(out, kBase + 0x18, _mm_unpackhi_pi32(low45, low67));
    const __m64 row0 = Get_81594e(out, kBase + 0x00);
    const __m64 row1 = Get_81594e(out, kBase + 0x10);
    Put_81594e(out, kBase + 0x38, _mm_unpackhi_pi32(high45, high67));
    Put_81594e(out, kBase + 0x28, _mm_unpacklo_pi32(high45, high67));
    const __m64 low01 = _mm_unpacklo_pi16(row0, row1);
    const __m64 high01 = _mm_unpackhi_pi16(row0, row1);
    const __m64 low23 = _mm_unpacklo_pi16(m2, m3);
    Put_81594e(out, kBase + 0x00, _mm_unpacklo_pi32(low01, low23));
    const __m64 high23 = _mm_unpackhi_pi16(m2, m3);
    Put_81594e(out, kBase + 0x10, _mm_unpackhi_pi32(low01, low23));
    Put_81594e(out, kBase + 0x30, _mm_unpackhi_pi32(high01, high23));
    Put_81594e(out, kBase + 0x20, _mm_unpacklo_pi32(high01, high23));
}

// The pass over all eight rows (0x00815A31..0x00815B1C; the same code at
// 0x00815BC5, 0x00815D5D and 0x00815ECB with other rows). Rows 1 and 2
// are scratch: row 1's slot gets m4 and row 2's m6 midway, and both are
// read back.
template <bool kFirst, int kBase>
__attribute__((target("mmx"))) inline void Pass8_81594e(
    short* out, const unsigned char* t) {
    constexpr int r0 = Row_81594e<kFirst, kBase>(0);
    constexpr int r1 = Row_81594e<kFirst, kBase>(1);
    constexpr int r2 = Row_81594e<kFirst, kBase>(2);
    constexpr int r3 = Row_81594e<kFirst, kBase>(3);
    constexpr int r4 = Row_81594e<kFirst, kBase>(4);
    constexpr int r5 = Row_81594e<kFirst, kBase>(5);
    constexpr int r6 = Row_81594e<kFirst, kBase>(6);
    constexpr int r7 = Row_81594e<kFirst, kBase>(7);

    __m64 m2 = Get_81594e(out, r3);
    __m64 m6 = Get_81594e(t, 0x30);
    __m64 m4 = m2;
    __m64 m7 = Get_81594e(out, r5);
    m4 = _mm_mulhi_pi16(m4, m6);
    __m64 m1 = Get_81594e(t, 0x40);
    m6 = _mm_mulhi_pi16(m6, m7);
    __m64 m5 = m1;
    m1 = _mm_mulhi_pi16(m1, m2);
    __m64 m3 = Get_81594e(out, r1);
    m5 = _mm_mulhi_pi16(m5, m7);
    __m64 m0 = Get_81594e(t, 0x20);
    m4 = _mm_add_pi16(m4, m2);
    m6 = _mm_add_pi16(m6, m7);
    m2 = _mm_add_pi16(m2, m1);
    m1 = Get_81594e(out, r7);
    m7 = _mm_add_pi16(m7, m5);
    m5 = m0;
    m0 = _mm_mulhi_pi16(m0, m3);
    m4 = _mm_adds_pi16(m4, m7);
    m5 = _mm_mulhi_pi16(m5, m1);
    m7 = Get_81594e(t, 0x50);
    m6 = _mm_subs_pi16(m6, m2);
    m0 = _mm_add_pi16(m0, m3);
    m3 = _mm_mulhi_pi16(m3, m7);
    m2 = Get_81594e(out, r2);
    m7 = _mm_mulhi_pi16(m7, m1);
    m5 = _mm_add_pi16(m5, m1);
    m1 = m2;
    m2 = _mm_mulhi_pi16(m2, Get_81594e(t, 0x28));
    m3 = _mm_subs_pi16(m3, m5);
    m5 = Get_81594e(out, r6);
    m0 = _mm_adds_pi16(m0, m7);
    m7 = m5;
    m0 = _mm_subs_pi16(m0, m4);
    m5 = _mm_mulhi_pi16(m5, Get_81594e(t, 0x28));
    m2 = _mm_add_pi16(m2, m1);
    m1 = _mm_mulhi_pi16(m1, Get_81594e(t, 0x48));
    m4 = _mm_adds_pi16(m4, m4);
    m4 = _mm_adds_pi16(m4, m0);
    m3 = _mm_subs_pi16(m3, m6);
    m5 = _mm_add_pi16(m5, m7);
    m6 = _mm_adds_pi16(m6, m6);
    m7 = _mm_mulhi_pi16(m7, Get_81594e(t, 0x48));
    m6 = _mm_adds_pi16(m6, m3);
    Put_81594e(out, r1, m4);
    m1 = _mm_subs_pi16(m1, m5);
    m4 = Get_81594e(t, 0x38);
    m5 = m3;
    m3 = _mm_mulhi_pi16(m3, m4);
    m7 = _mm_adds_pi16(m7, m2);
    Put_81594e(out, r2, m6);
    m2 = m0;
    m6 = Get_81594e(out, r0);
    m0 = _mm_mulhi_pi16(m0, m4);
    m5 = _mm_add_pi16(m5, m3);
    m3 = Get_81594e(out, r4);
    m5 = _mm_subs_pi16(m5, m1);
    m2 = _mm_add_pi16(m2, m0);
    m6 = _mm_subs_pi16(m6, m3);
    m0 = m6;
    m6 = _mm_mulhi_pi16(m6, m4);
    m3 = _mm_adds_pi16(m3, m3);
    m1 = _mm_adds_pi16(m1, m1);
    m3 = _mm_adds_pi16(m3, m0);
    m1 = _mm_adds_pi16(m1, m5);
    m4 = _mm_mulhi_pi16(m4, m3);
    m6 = _mm_adds_pi16(m6, m0);
    m6 = _mm_subs_pi16(m6, m2);
    m2 = _mm_adds_pi16(m2, m2);
    m0 = Get_81594e(out, r1);
    m2 = _mm_adds_pi16(m2, m6);
    m4 = _mm_add_pi16(m4, m3);
    m3 = Get_81594e(out, r2);

    Finish_81594e<!kFirst>(t, m0, m1, m2, m3, m4, m5, m6, m7);
    if (kFirst) {
        Transpose_81594e<kBase>(out, m0, m1, m2, m3, m4, m5, m6, m7);
    } else {
        PutRows_81594e<kBase>(out, m0, m1, m2, m3, m4, m5, m6, m7);
    }
}

// The pass over rows 0..3 with rows 4..7 taken as zero (0x008160C5..
// 0x0081615E; the same code at 0x00816208 and 0x00816325): the products
// of rows 5 and 7 drop out, row 3's odd part is negated from zero
// (`pxor`; `psubsw`), and row 0 alone gives both even halves.
template <bool kFirst, int kBase>
__attribute__((target("mmx"))) inline void Pass4_81603f(
    short* out, const unsigned char* t) {
    constexpr int r0 = Row_81594e<kFirst, kBase>(0);
    constexpr int r1 = Row_81594e<kFirst, kBase>(1);
    constexpr int r2 = Row_81594e<kFirst, kBase>(2);
    constexpr int r3 = Row_81594e<kFirst, kBase>(3);

    __m64 m2 = Get_81594e(out, r3);
    __m64 m6 = Get_81594e(t, 0x30);
    __m64 m4 = m2;
    __m64 m1 = Get_81594e(t, 0x40);
    m4 = _mm_mulhi_pi16(m4, m6);
    __m64 m3 = Get_81594e(out, r1);
    m1 = _mm_mulhi_pi16(m1, m2);
    __m64 m0 = Get_81594e(t, 0x20);
    m4 = _mm_add_pi16(m4, m2);
    m6 = Zero_81594e();
    m2 = _mm_add_pi16(m2, m1);
    __m64 m5 = Get_81594e(out, r2);
    m0 = _mm_mulhi_pi16(m0, m3);
    m1 = m5;
    m0 = _mm_add_pi16(m0, m3);
    m3 = _mm_mulhi_pi16(m3, Get_81594e(t, 0x50));
    m6 = _mm_subs_pi16(m6, m2);
    m5 = _mm_mulhi_pi16(m5, Get_81594e(t, 0x28));
    m0 = _mm_subs_pi16(m0, m4);
    __m64 m7 = Get_81594e(out, r2);
    m4 = _mm_adds_pi16(m4, m4);
    m7 = _mm_add_pi16(m7, m5);
    m4 = _mm_adds_pi16(m4, m0);
    m1 = _mm_mulhi_pi16(m1, Get_81594e(t, 0x48));
    m3 = _mm_subs_pi16(m3, m6);
    Put_81594e(out, r1, m4);
    m6 = _mm_adds_pi16(m6, m6);
    m4 = Get_81594e(t, 0x38);
    m6 = _mm_adds_pi16(m6, m3);
    m5 = m3;
    m3 = _mm_mulhi_pi16(m3, m4);
    Put_81594e(out, r2, m6);
    m2 = m0;
    m6 = Get_81594e(out, r0);
    m0 = _mm_mulhi_pi16(m0, m4);
    m5 = _mm_add_pi16(m5, m3);
    m2 = _mm_add_pi16(m2, m0);
    m5 = _mm_subs_pi16(m5, m1);
    m6 = _mm_mulhi_pi16(m6, m4);
    m6 = _mm_add_pi16(m6, Get_81594e(out, r0));
    m1 = _mm_adds_pi16(m1, m1);
    m4 = m6;
    m1 = _mm_adds_pi16(m1, m5);
    m6 = _mm_subs_pi16(m6, m2);
    m2 = _mm_adds_pi16(m2, m2);
    m0 = Get_81594e(out, r1);
    m2 = _mm_adds_pi16(m2, m6);
    m3 = Get_81594e(out, r2);

    Finish_81594e<!kFirst>(t, m0, m1, m2, m3, m4, m5, m6, m7);
    if (kFirst) {
        Transpose_81594e<kBase>(out, m0, m1, m2, m3, m4, m5, m6, m7);
    } else {
        PutRows_81594e<kBase>(out, m0, m1, m2, m3, m4, m5, m6, m7);
    }
}

// The pass over rows 0 and 1 with rows 2..7 taken as zero, all additions
// wrapping (0x008164FA..0x00816568 first; 0x008165DC..0x00816690 and
// 0x00816694..0x0081674A second). The second pass adds the words of 8 to
// the even part twice, once for each of its two copies (0x00816610,
// 0x00816614), and stores row 1 twice (0x00816675, 0x0081667D). The
// differences are held (Keep_81594e): with wrapping arithmetic GCC would
// fold `2 * a + (b - a)` into `a + b` and drop instructions; so is the
// copy of m5 in m1, which the original doubles separately.
template <bool kFirst, int kBase>
__attribute__((target("mmx"))) inline void Pass2_816449(
    short* out, const unsigned char* t) {
    constexpr int r0 = Row_81594e<kFirst, kBase>(0);
    constexpr int r1 = Row_81594e<kFirst, kBase>(1);

    __m64 m7 = Get_81594e(out, r1);
    __m64 m0 = Get_81594e(t, 0x20);
    __m64 m3 = Get_81594e(t, 0x50);
    m0 = _mm_mulhi_pi16(m0, m7);
    m3 = _mm_mulhi_pi16(m3, m7);
    __m64 m6 = Get_81594e(out, r0);
    __m64 m4 = Get_81594e(t, 0x38);
    m0 = _mm_add_pi16(m0, m7);
    __m64 m1 = m6;
    m6 = _mm_mulhi_pi16(m6, m4);
    __m64 m2 = m0;
    __m64 m5 = m3;
    m2 = _mm_mulhi_pi16(m2, m4);
    m5 = _mm_mulhi_pi16(m5, m4);
    m6 = _mm_add_pi16(m6, m1);
    m4 = Keep_81594e(m6);
    if (!kFirst) {
        m6 = _mm_add_pi16(m6, Get_81594e(t, 0x58));
        m4 = _mm_add_pi16(m4, Get_81594e(t, 0x58));
    }
    m2 = _mm_add_pi16(m2, m0);
    m5 = _mm_add_pi16(m5, m3);
    m7 = m6;
    m1 = Keep_81594e(m5);
    m6 = Keep_81594e(_mm_sub_pi16(m6, m2));
    m4 = Keep_81594e(_mm_sub_pi16(m4, m3));
    m7 = Keep_81594e(_mm_sub_pi16(m7, m0));
    m2 = _mm_add_pi16(m2, m2);
    m3 = _mm_add_pi16(m3, m3);
    m0 = _mm_add_pi16(m0, m0);
    m2 = _mm_add_pi16(m2, m6);
    m3 = _mm_add_pi16(m3, m4);
    if (!kFirst) {
        Put_81594e(out, kBase + 0x40, _mm_srai_pi16(m4, 0x4));
        Put_81594e(out, kBase + 0x30, _mm_srai_pi16(m3, 0x4));
    }
    m2 = Keep_81594e(_mm_sub_pi16(m2, m1));
    m6 = Keep_81594e(_mm_sub_pi16(m6, m5));
    m1 = _mm_add_pi16(m1, m1);
    m5 = _mm_add_pi16(m5, m5);
    m0 = _mm_add_pi16(m0, m7);
    m1 = _mm_add_pi16(m1, m2);
    m5 = _mm_add_pi16(m5, m6);
    if (kFirst) {
        Transpose_81594e<kBase>(out, m0, m1, m2, m3, m4, m5, m6, m7);
    } else {
        Put_81594e(out, kBase + 0x70, _mm_srai_pi16(m7, 0x4));
        Put_81594e(out, kBase + 0x00, _mm_srai_pi16(m0, 0x4));
        Put_81594e(out, kBase + 0x10, _mm_srai_pi16(m1, 0x4));
        Put_81594e(out, kBase + 0x20, _mm_srai_pi16(m2, 0x4));
        Put_81594e(out, kBase + 0x50, _mm_srai_pi16(m5, 0x4));
        Put_81594e(out, kBase + 0x60, _mm_srai_pi16(m6, 0x4));
    }
}

// The dequantisation of all 64 words, eight products then eight stores,
// twice (0x00815974..0x00815A2D).
__attribute__((target("mmx"))) inline void Dequantise8_81594e(
    const short* c, const short* q, short* out) {
    for (int group = 0; group < 0x80; group += 0x40) {
        const __m64 p0 = Product_81594e(c, q, group + 0x00);
        const __m64 p1 = Product_81594e(c, q, group + 0x08);
        const __m64 p2 = Product_81594e(c, q, group + 0x10);
        const __m64 p3 = Product_81594e(c, q, group + 0x18);
        const __m64 p4 = Product_81594e(c, q, group + 0x20);
        const __m64 p5 = Product_81594e(c, q, group + 0x28);
        const __m64 p6 = Product_81594e(c, q, group + 0x30);
        const __m64 p7 = Product_81594e(c, q, group + 0x38);
        Put_81594e(out, group + 0x00, p0);
        Put_81594e(out, group + 0x08, p1);
        Put_81594e(out, group + 0x10, p2);
        Put_81594e(out, group + 0x18, p3);
        Put_81594e(out, group + 0x20, p4);
        Put_81594e(out, group + 0x28, p5);
        Put_81594e(out, group + 0x30, p6);
        Put_81594e(out, group + 0x38, p7);
    }
}

// The reordering dequantisation of 0x008148F7 and 0x0081523D (0x0081491D..
// 0x00814C2B, byte for byte the same at 0x00815263): the sixteen product
// rows are cut into words with the one-word masks M0..M3 at +0x00..+0x18
// (`pand`, `pxor` to clear what was taken, `psllq`/`psrlq` by 16, 32, 48
// to move a word, `por` to join) and the output rows assembled in the
// original's order; the rows at +0x40 and +0x50 are stored early and
// or-ed into the last two (0x00814BF2, 0x00814C1D). Written instruction
// by instruction, registers as the original's mm0..mm7.
__attribute__((target("mmx"), always_inline)) inline void Reorder_8148f7(
    const short* c, const short* q, short* out, const unsigned char* t) {
    __m64 m0 = Product_81594e(c, q, 0x00);
    __m64 m1 = Product_81594e(c, q, 0x10);
    __m64 m2 = Get_81594e(t, 0x00);
    __m64 m3 = m0;
    __m64 m4 = Product_81594e(c, q, 0x08);
    m0 = _mm_srli_si64(m0, 0x10);
    m3 = _mm_and_si64(m3, m2);
    __m64 m5 = m0;
    __m64 m6 = m1;
    m5 = Keep_81594e(_mm_and_si64(m5, m2));
    m6 = _mm_slli_si64(m6, 0x20);
    __m64 m7 = Get_81594e(t, 0x18);
    m0 = _mm_xor_si64(m0, m5);
    m7 = Keep_81594e(_mm_and_si64(m7, m6));
    m0 = _mm_or_si64(m0, m3);
    m6 = _mm_xor_si64(m6, m7);
    m0 = _mm_or_si64(m0, m7);
    m7 = Get_81594e(t, 0x18);
    m3 = m4;
    Put_81594e(out, 0x00, m0);
    m3 = _mm_and_si64(m3, m2);
    m0 = Product_81594e(c, q, 0x20);
    m3 = _mm_slli_si64(m3, 0x10);
    m7 = _mm_and_si64(m7, m1);
    m5 = _mm_or_si64(m5, m3);
    m7 = _mm_or_si64(m7, m6);
    m3 = Product_81594e(c, q, 0x18);
    m7 = _mm_or_si64(m7, m5);
    m4 = _mm_srli_si64(m4, 0x10);
    Put_81594e(out, 0x10, m7);
    m5 = m4;
    m7 = m0;
    m4 = _mm_srli_si64(m4, 0x10);
    m7 = _mm_srli_si64(m7, 0x30);
    m6 = m2;
    m5 = _mm_and_si64(m5, m2);
    m6 = Keep_81594e(_mm_and_si64(m6, m4));
    Put_81594e(out, 0x50, m7);
    m4 = _mm_xor_si64(m4, m6);
    m1 = _mm_srli_si64(m1, 0x20);
    m4 = _mm_or_si64(m4, m5);
    m7 = Get_81594e(t, 0x18);
    m1 = _mm_and_si64(m1, m2);
    m5 = Product_81594e(c, q, 0x30);
    m0 = _mm_slli_si64(m0, 0x10);
    m7 = _mm_and_si64(m7, m0);
    Put_81594e(out, 0x40, m1);
    m7 = _mm_or_si64(m7, m4);
    m4 = m3;
    m3 = _mm_and_si64(m3, m2);
    m1 = Get_81594e(t, 0x10);
    m3 = _mm_slli_si64(m3, 0x20);
    m7 = _mm_or_si64(m7, m3);
    m3 = m5;
    m3 = _mm_slli_si64(m3, 0x30);
    m1 = _mm_and_si64(m1, m0);
    Put_81594e(out, 0x20, m7);
    m6 = _mm_or_si64(m6, m3);
    m7 = Get_81594e(t, 0x08);
    m6 = _mm_or_si64(m6, m1);
    m1 = Product_81594e(c, q, 0x38);
    m7 = _mm_and_si64(m7, m4);
    m7 = _mm_or_si64(m7, m6);
    m0 = _mm_and_si64(m0, Get_81594e(t, 0x08));
    m4 = _mm_srli_si64(m4, 0x20);
    Put_81594e(out, 0x30, m7);
    m6 = m4;
    m7 = Get_81594e(t, 0x18);
    m4 = _mm_and_si64(m4, m2);
    m3 = Get_81594e(t, 0x08);
    m7 = _mm_and_si64(m7, m1);
    m3 = _mm_and_si64(m3, m5);
    m0 = _mm_or_si64(m0, m4);
    m3 = _mm_slli_si64(m3, 0x10);
    m7 = _mm_or_si64(m7, m0);
    m4 = Get_81594e(t, 0x10);
    m7 = _mm_or_si64(m7, m3);
    m0 = Product_81594e(c, q, 0x50);
    m3 = m4;
    m4 = _mm_and_si64(m4, m5);
    Put_81594e(out, 0x08, m7);
    m6 = _mm_or_si64(m6, m4);
    m4 = m3;
    m6 = _mm_srli_si64(m6, 0x10);
    m7 = m0;
    m4 = _mm_and_si64(m4, m1);
    m7 = _mm_slli_si64(m7, 0x30);
    m6 = _mm_or_si64(m6, m4);
    m4 = Product_81594e(c, q, 0x58);
    m7 = _mm_or_si64(m7, m6);
    m3 = _mm_srli_si64(m3, 0x10);
    Put_81594e(out, 0x18, m7);
    m3 = _mm_and_si64(m3, m1);
    m5 = _mm_srli_si64(m5, 0x30);
    m1 = _mm_and_si64(m1, m2);
    m6 = Product_81594e(c, q, 0x68);
    m5 = _mm_or_si64(m5, m3);
    m0 = _mm_srli_si64(m0, 0x10);
    m7 = m4;
    m3 = m2;
    m7 = _mm_slli_si64(m7, 0x30);
    m3 = Keep_81594e(_mm_and_si64(m3, m0));
    m0 = _mm_xor_si64(m0, m3);
    m3 = _mm_slli_si64(m3, 0x20);
    m7 = _mm_or_si64(m7, m5);
    m5 = m6;
    m6 = _mm_and_si64(m6, Get_81594e(t, 0x08));
    m7 = _mm_or_si64(m7, m3);
    m6 = _mm_slli_si64(m6, 0x20);
    m0 = _mm_or_si64(m0, m1);
    Put_81594e(out, 0x28, m7);
    m0 = _mm_or_si64(m0, m6);
    m7 = Product_81594e(c, q, 0x78);
    m6 = m5;
    m5 = _mm_srli_si64(m5, 0x20);
    m6 = _mm_and_si64(m6, m2);
    m1 = m5;
    Put_81594e(out, 0x38, m0);
    m1 = Keep_81594e(_mm_and_si64(m1, m2));
    m0 = Product_81594e(c, q, 0x70);
    m3 = m7;
    m3 = _mm_slli_si64(m3, 0x10);
    m7 = _mm_and_si64(m7, Get_81594e(t, 0x18));
    m5 = _mm_xor_si64(m5, m1);
    m6 = _mm_or_si64(m6, m5);
    m5 = m3;
    m5 = Keep_81594e(_mm_and_si64(m5, Get_81594e(t, 0x18)));
    m7 = _mm_or_si64(m7, m1);
    m1 = Product_81594e(c, q, 0x60);
    m3 = _mm_xor_si64(m3, m5);
    m7 = _mm_or_si64(m7, m3);
    m6 = _mm_or_si64(m6, m5);
    m5 = m0;
    Put_81594e(out, 0x78, m7);
    m5 = _mm_srli_si64(m5, 0x10);
    m5 = _mm_and_si64(m5, Get_81594e(t, 0x10));
    m7 = m0;
    m6 = _mm_or_si64(m6, m5);
    m0 = Keep_81594e(_mm_and_si64(m0, m2));
    m7 = _mm_xor_si64(m7, m0);
    m0 = _mm_slli_si64(m0, 0x20);
    Put_81594e(out, 0x68, m6);
    m4 = _mm_srli_si64(m4, 0x10);
    m5 = Product_81594e(c, q, 0x48);
    m7 = _mm_slli_si64(m7, 0x10);
    m6 = m7;
    m3 = Get_81594e(t, 0x10);
    m6 = _mm_slli_si64(m6, 0x10);
    m7 = _mm_and_si64(m7, Get_81594e(t, 0x18));
    m3 = _mm_and_si64(m3, m1);
    m7 = _mm_or_si64(m7, m0);
    m0 = m1;
    m1 = _mm_and_si64(m1, Get_81594e(t, 0x18));
    m6 = _mm_or_si64(m6, m3);
    m3 = m4;
    m1 = _mm_srli_si64(m1, 0x20);
    m3 = _mm_and_si64(m3, m2);
    m7 = _mm_or_si64(m7, m1);
    m7 = _mm_or_si64(m7, m3);
    m3 = m4;
    m3 = _mm_and_si64(m3, Get_81594e(t, 0x08));
    m1 = m5;
    Put_81594e(out, 0x58, m7);
    m5 = _mm_srli_si64(m5, 0x30);
    m7 = Product_81594e(c, q, 0x40);
    m6 = _mm_or_si64(m6, m3);
    m6 = _mm_or_si64(m6, m5);
    m4 = _mm_and_si64(m4, Get_81594e(t, 0x10));
    m0 = _mm_slli_si64(m0, 0x20);
    Put_81594e(out, 0x48, m6);
    m6 = m0;
    m0 = _mm_and_si64(m0, Get_81594e(t, 0x18));
    m6 = _mm_slli_si64(m6, 0x10);
    m5 = Product_81594e(c, q, 0x28);
    m3 = m1;
    m1 = _mm_srli_si64(m1, 0x10);
    m1 = _mm_and_si64(m1, Get_81594e(t, 0x08));
    m0 = _mm_or_si64(m0, m4);
    m2 = _mm_and_si64(m2, m7);
    m0 = _mm_or_si64(m0, m1);
    m0 = _mm_or_si64(m0, m2);
    m3 = _mm_slli_si64(m3, 0x10);
    m4 = m3;
    m2 = m5;
    Put_81594e(out, 0x70, m0);
    m2 = _mm_srli_si64(m2, 0x30);
    m4 = _mm_and_si64(m4, Get_81594e(t, 0x10));
    m6 = _mm_or_si64(m6, m2);
    m2 = Get_81594e(t, 0x08);
    m6 = _mm_or_si64(m6, m4);
    m2 = _mm_and_si64(m2, m7);
    m3 = _mm_slli_si64(m3, 0x20);
    m3 = _mm_or_si64(m3, Get_81594e(out, 0x50));
    m6 = _mm_or_si64(m6, m2);
    m2 = Get_81594e(t, 0x18);
    m5 = _mm_slli_si64(m5, 0x10);
    Put_81594e(out, 0x60, m6);
    m2 = Keep_81594e(_mm_and_si64(m2, m5));
    m6 = Get_81594e(t, 0x10);
    m5 = _mm_xor_si64(m5, m2);
    m6 = _mm_and_si64(m6, m7);
    m2 = _mm_srli_si64(m2, 0x20);
    m7 = _mm_and_si64(m7, Get_81594e(t, 0x18));
    m3 = _mm_or_si64(m3, m2);
    m7 = _mm_or_si64(m7, Get_81594e(out, 0x40));
    m6 = _mm_or_si64(m6, m3);
    m7 = _mm_or_si64(m7, m5);
    Put_81594e(out, 0x50, m6);
    Put_81594e(out, 0x40, m7);
}

}  // namespace

// 0x008158F9, 85 bytes. The DC-only transform: with the first coefficient
// zero (the `test cx,cx; je` at 0x00815905) the 64 output words are
// cleared (`rep stosd`, 32 dwords); otherwise (coefficient * factor + 15)
// >> 5, both words sign-extended (`movsx`), is spread to both halves of a
// dword (`and 0xFFFF`, `imul 0x10001`) and stored over all 64 words,
// four dwords per turn, eight turns. cdecl, three words, `ebp` frame,
// bare `ret`.
void TransformDc_8158f9(const short* coefficients, const short* factors,
                        unsigned* output) {
    const short first = coefficients[0];
    if (first == 0) {
        ::nfs::FillWords(output, 0, 0x20);
        return;
    }
    const int product = static_cast<int>(factors[0]) * first;
    const unsigned word = static_cast<unsigned>((product + 0xf) >> 5) & 0xffffu;
    const unsigned both = word * 0x10001u;
    unsigned* at = output;
    for (int turn = 8; turn != 0; --turn) {
        at[0] = both;
        at[1] = both;
        at[2] = both;
        at[3] = both;
        at += 4;
    }
}

// 0x008148F7, 2374 bytes. Reorders and dequantises the 64 coefficients
// (Reorder_8148f7), then the full two-pass transform: the first pass down
// each half-block with a transposing store, the second down each column
// half with the rounding. cdecl, three words, bare `ret`.
__attribute__((target("mmx"))) void InverseTransformReordered8_8148f7(
    const short* coefficients, const short* factors, short* output) {
    const unsigned char* const t = Table_81594e();
    Reorder_8148f7(coefficients, factors, output, t);
    Pass8_81594e<true, 0x00>(output, t);
    Pass8_81594e<true, 0x40>(output, t);
    Pass8_81594e<false, 0x00>(output, t);
    Pass8_81594e<false, 0x08>(output, t);
}

// 0x0081523D, 1724 bytes. The reordering dequantisation of 0x008148F7,
// then the transform of 0x0081603F over rows 0..3 only (the rows the
// reorder writes at +0x40..+0x78 and the right half of rows 0..3 are
// overwritten unread). cdecl, three words, bare `ret`.
__attribute__((target("mmx"))) void InverseTransformReordered4_81523d(
    const short* coefficients, const short* factors, short* output) {
    const unsigned char* const t = Table_81594e();
    Reorder_8148f7(coefficients, factors, output, t);
    Pass4_81603f<true, 0x00>(output, t);
    Pass4_81603f<false, 0x00>(output, t);
    Pass4_81603f<false, 0x08>(output, t);
}

// 0x0081594E, 1777 bytes. All 64 coefficients times the 64 factors in
// place (Dequantise8_81594e), then the two passes of 0x008148F7. cdecl,
// three words, bare `ret`.
__attribute__((target("mmx"))) void InverseTransform8_81594e(
    const short* coefficients, const short* factors, short* output) {
    const unsigned char* const t = Table_81594e();
    Dequantise8_81594e(coefficients, factors, output);
    Pass8_81594e<true, 0x00>(output, t);
    Pass8_81594e<true, 0x40>(output, t);
    Pass8_81594e<false, 0x00>(output, t);
    Pass8_81594e<false, 0x08>(output, t);
}

// 0x0081603F, 1034 bytes. The left half of rows 0..3 times the factors
// (0x00816065..0x0081609D), everything else cleared, stores in the
// original's order; then one first pass over rows 0..3 and the second
// pass over both column halves, rows 4..7 taken as zero. cdecl, three
// words, bare `ret`.
__attribute__((target("mmx"))) void InverseTransform4_81603f(
    const short* coefficients, const short* factors, short* output) {
    const unsigned char* const t = Table_81594e();
    const __m64 p0 = Product_81594e(coefficients, factors, 0x00);
    const __m64 p1 = Product_81594e(coefficients, factors, 0x10);
    const __m64 p2 = Product_81594e(coefficients, factors, 0x20);
    const __m64 p3 = Product_81594e(coefficients, factors, 0x30);
    Put_81594e(output, 0x00, p0);
    // The zero as an MMX register (`pxor mm5,mm5`), stored eleven times
    // written out, as the original does, not as a loop of integer stores.
    const __m64 zero = Zero_81594e();
    Put_81594e(output, 0x08, zero);
    Put_81594e(output, 0x10, p1);
    Put_81594e(output, 0x18, zero);
    Put_81594e(output, 0x20, p2);
    Put_81594e(output, 0x28, zero);
    Put_81594e(output, 0x30, p3);
    Put_81594e(output, 0x38, zero);
    Put_81594e(output, 0x40, zero);
    Put_81594e(output, 0x48, zero);
    Put_81594e(output, 0x50, zero);
    Put_81594e(output, 0x58, zero);
    Put_81594e(output, 0x60, zero);
    Put_81594e(output, 0x68, zero);
    Put_81594e(output, 0x70, zero);
    Put_81594e(output, 0x78, zero);
    Pass4_81603f<true, 0x00>(output, t);
    Pass4_81603f<false, 0x00>(output, t);
    Pass4_81603f<false, 0x08>(output, t);
}

// 0x00816449, 777 bytes. Referenced nowhere in the image. Only the first
// four coefficients are read, undequantised: the reorder's first two
// steps with the other product rows taken as zero put them into rows 0
// and 1 (0x0081646B..0x008164BE), everything else is cleared, then the
// two passes over rows 0 and 1 (Pass2_816449). The zeros the original
// shuffles are kept as registers (Zero_81594e) so its masking survives
// as written. cdecl, two words, bare `ret`.
__attribute__((target("mmx"))) void InverseTransform2_816449(
    const short* coefficients, short* output) {
    const unsigned char* const t = Table_81594e();
    __m64 m0 = Get_81594e(coefficients, 0x00);
    const __m64 m1 = Zero_81594e();
    const __m64 m2 = Get_81594e(t, 0x00);
    __m64 m3 = m0;
    __m64 m4 = Zero_81594e();
    m0 = _mm_srli_si64(m0, 0x10);
    m3 = _mm_and_si64(m3, m2);
    __m64 m5 = m0;
    __m64 m6 = Keep_81594e(m1);
    m5 = Keep_81594e(_mm_and_si64(m5, m2));
    __m64 m7 = Get_81594e(t, 0x18);
    m0 = _mm_xor_si64(m0, m5);
    m7 = Keep_81594e(_mm_and_si64(m7, m6));
    m0 = _mm_or_si64(m0, m3);
    m6 = _mm_xor_si64(m6, m7);
    m0 = _mm_or_si64(m0, m7);
    m7 = Get_81594e(t, 0x18);
    m3 = m4;
    Put_81594e(output, 0x00, m0);
    m3 = _mm_and_si64(m3, m2);
    m3 = _mm_slli_si64(m3, 0x10);
    m7 = _mm_and_si64(m7, m1);
    m5 = _mm_or_si64(m5, m3);
    m7 = _mm_or_si64(m7, m6);
    m7 = _mm_or_si64(m7, m5);
    m4 = _mm_srli_si64(m4, 0x10);
    Put_81594e(output, 0x10, m7);
    Put_81594e(output, 0x20, m4);
    Put_81594e(output, 0x30, m4);
    Put_81594e(output, 0x08, m4);
    Put_81594e(output, 0x18, m4);
    Put_81594e(output, 0x28, m4);
    Put_81594e(output, 0x38, m4);
    Put_81594e(output, 0x78, m4);
    Put_81594e(output, 0x68, m4);
    Put_81594e(output, 0x58, m4);
    Put_81594e(output, 0x48, m4);
    Put_81594e(output, 0x70, m4);
    Put_81594e(output, 0x60, m4);
    Put_81594e(output, 0x50, m4);
    Put_81594e(output, 0x40, m4);
    Pass2_816449<true, 0x00>(output, t);
    Pass2_816449<false, 0x00>(output, t);
    Pass2_816449<false, 0x08>(output, t);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008158f9, nfs::video::TransformDc_8158f9);
NFS_DIAGNOSTIC_CODE(0x008158f9, nfs::video::TransformDc_8158f9);
NFS_BIND_CODE(0x008148f7, nfs::video::InverseTransformReordered8_8148f7);
NFS_DIAGNOSTIC_CODE(0x008148f7, nfs::video::InverseTransformReordered8_8148f7);
NFS_BIND_CODE(0x0081523d, nfs::video::InverseTransformReordered4_81523d);
NFS_DIAGNOSTIC_CODE(0x0081523d, nfs::video::InverseTransformReordered4_81523d);
NFS_BIND_CODE(0x0081594e, nfs::video::InverseTransform8_81594e);
NFS_DIAGNOSTIC_CODE(0x0081594e, nfs::video::InverseTransform8_81594e);
NFS_BIND_CODE(0x0081603f, nfs::video::InverseTransform4_81603f);
NFS_DIAGNOSTIC_CODE(0x0081603f, nfs::video::InverseTransform4_81603f);
NFS_BIND_CODE(0x00816449, nfs::video::InverseTransform2_816449);
NFS_DIAGNOSTIC_CODE(0x00816449, nfs::video::InverseTransform2_816449);
