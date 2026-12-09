#include <cstddef>
#include <cstdint>
#include <emmintrin.h>

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"

// The SSE2 inverse transforms of the movie decoder; belongs next to
// video/inversetransform.cpp (0x008175A4) and video/reconstructsimd.cpp
// (0x008191C8, the DC-only form of the same set). 0x0080673D
// (video/blockroutines.cpp) fills the table 0x009C6840 with 0x008191C8
// for entries 0..1, 0x00818DC7 for 2..10 and 0x008188CE for the rest.
//
// Both take (coefficients, factors, output), cdecl, three words, bare
// `ret`, and work on 8x8 words, one row per aligned 16 bytes (`movdqa`):
// the rows of `coefficients` times the rows of `factors` (`pmullw`) are
// stored to `output`, and `output` is then transformed in place: a pass
// down the columns, a transpose, the same pass again with the words of 8
// at 0x0090BA80 added (`paddsw`) and a shift right by 4 (`psraw`). The
// multipliers are the eight-word rows at 0x0090BAA0 + 0x00..0x60
// (`pmulhw`). Additions are wrapping (`paddw`) or saturating (`paddsw`,
// `psubsw`) exactly where the original has them. Every instruction below
// is one of the original's, in its order; `output` is the scratch between
// the steps, as in the original.

namespace nfs::video {
namespace {

struct alignas(16) Sse2InverseTransformConstants {
    std::uint16_t rounding[8];
    std::uint16_t reserved[8];
    std::uint16_t multipliers[7][8];
};

static_assert(alignof(Sse2InverseTransformConstants) == 16);
static_assert(offsetof(Sse2InverseTransformConstants, multipliers) == 0x20);
static_assert(sizeof(Sse2InverseTransformConstants::multipliers[0]) == 16);
static_assert(sizeof(Sse2InverseTransformConstants) == 0x90);

#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
// Legacy SSE2 memory operands require the base and every row to be aligned.
constinit const Sse2InverseTransformConstants sse2InverseTransformConstants{
    {8, 8, 8, 8, 8, 8, 8, 8},
    {},
    {
        {0xfb15, 0xfb15, 0xfb15, 0xfb15, 0xfb15, 0xfb15, 0xfb15, 0xfb15},
        {0xec83, 0xec83, 0xec83, 0xec83, 0xec83, 0xec83, 0xec83, 0xec83},
        {0xd4db, 0xd4db, 0xd4db, 0xd4db, 0xd4db, 0xd4db, 0xd4db, 0xd4db},
        {0xb505, 0xb505, 0xb505, 0xb505, 0xb505, 0xb505, 0xb505, 0xb505},
        {0x8e3a, 0x8e3a, 0x8e3a, 0x8e3a, 0x8e3a, 0x8e3a, 0x8e3a, 0x8e3a},
        {0x61f8, 0x61f8, 0x61f8, 0x61f8, 0x61f8, 0x61f8, 0x61f8, 0x61f8},
        {0x31f1, 0x31f1, 0x31f1, 0x31f1, 0x31f1, 0x31f1, 0x31f1, 0x31f1},
    },
};
#endif

const Sse2InverseTransformConstants& InverseTransformConstants() {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
    return sse2InverseTransformConstants;
#else
    return *reinterpret_cast<const Sse2InverseTransformConstants*>(
        NFS_DATA(0x0090ba80u));
#endif
}

__attribute__((target("sse2"))) inline __m128i Row_8188ce(const short* at,
                                                           int offset) {
    return _mm_load_si128(reinterpret_cast<const __m128i*>(
        reinterpret_cast<const unsigned char*>(at) + offset));
}

__attribute__((target("sse2"))) inline void Put_8188ce(short* at, int offset,
                                                       __m128i value) {
    _mm_store_si128(
        reinterpret_cast<__m128i*>(reinterpret_cast<unsigned char*>(at) +
                                   offset),
        value);
}

// A multiplier row at 0x0090BAA0 + offset. The original takes the base
// once (`lea ecx,ds:0x0090BAA0`) and reads [ecx+offset]; the barrier keeps
// GCC from folding each row into an address of its own.
__attribute__((target("sse2"))) inline __m128i Factor_8188ce(unsigned offset) {
    return _mm_load_si128(reinterpret_cast<const __m128i*>(
        ::nfs::OpaqueAt<const unsigned char>(
            NFS_ADDR(InverseTransformConstants()) +
            offsetof(Sse2InverseTransformConstants, multipliers)) +
        offset));
}

// The second pass's rounding before the shift (`paddsw` of the words at
// 0x0090BA80, then `psraw 4`, split as in the original).
template <bool kLast>
__attribute__((target("sse2"))) inline __m128i Round_8188ce(__m128i value) {
    return kLast ? _mm_adds_epi16(
                       value, _mm_load_si128(reinterpret_cast<const __m128i*>(
                                  InverseTransformConstants().rounding)))
                 : value;
}

template <bool kLast>
__attribute__((target("sse2"))) inline __m128i Shift_8188ce(__m128i value) {
    return kLast ? _mm_srai_epi16(value, 0x4) : value;
}

// The end of a pass, common to both forms (0x00818A8D..0x00818AF1 and
// 0x00818D13..0x00818DBF; 0x00818EEC..0x00818F50 and 0x00819114..
// 0x008191C0).
template <bool kLast>
__attribute__((target("sse2"))) inline void Finish_8188ce(
    short* out, __m128i x0, __m128i x1, __m128i x2, __m128i x4, __m128i x5,
    __m128i x6, __m128i x7) {
    x2 = _mm_subs_epi16(x2, x1);
    x2 = Round_8188ce<kLast>(x2);
    x1 = _mm_adds_epi16(x1, x1);
    x1 = _mm_adds_epi16(x1, x2);
    x2 = Shift_8188ce<kLast>(x2);
    x4 = _mm_subs_epi16(x4, x7);
    x1 = Shift_8188ce<kLast>(x1);
    __m128i x3 = Row_8188ce(out, 0x20);
    x7 = _mm_adds_epi16(x7, x7);
    Put_8188ce(out, 0x20, x2);
    x7 = _mm_adds_epi16(x7, x4);
    Put_8188ce(out, 0x10, x1);
    x4 = _mm_subs_epi16(x4, x3);
    x4 = Round_8188ce<kLast>(x4);
    x3 = _mm_adds_epi16(x3, x3);
    x3 = _mm_adds_epi16(x3, x4);
    x4 = Shift_8188ce<kLast>(x4);
    x6 = _mm_subs_epi16(x6, x5);
    x3 = Shift_8188ce<kLast>(x3);
    x6 = Round_8188ce<kLast>(x6);
    x5 = _mm_adds_epi16(x5, x5);
    x5 = _mm_adds_epi16(x5, x6);
    x6 = Shift_8188ce<kLast>(x6);
    Put_8188ce(out, 0x40, x4);
    x5 = Shift_8188ce<kLast>(x5);
    Put_8188ce(out, 0x30, x3);
    x7 = _mm_subs_epi16(x7, x0);
    x7 = Round_8188ce<kLast>(x7);
    x0 = _mm_adds_epi16(x0, x0);
    x0 = _mm_adds_epi16(x0, x7);
    x7 = Shift_8188ce<kLast>(x7);
    Put_8188ce(out, 0x60, x6);
    x0 = Shift_8188ce<kLast>(x0);
    Put_8188ce(out, 0x50, x5);
    Put_8188ce(out, 0x70, x7);
    Put_8188ce(out, 0x00, x0);
}

// The pass over all eight rows (0x00818957..0x00818AF1, the second from
// 0x00818BDD).
template <bool kLast>
__attribute__((target("sse2"))) inline void Pass8_8188ce(short* out) {
    __m128i x2 = Row_8188ce(out, 0x30);
    __m128i x6 = Factor_8188ce(0x20);
    __m128i x4 = x2;
    __m128i x7 = Row_8188ce(out, 0x50);
    x4 = _mm_mulhi_epi16(x4, x6);
    __m128i x1 = Factor_8188ce(0x40);
    x6 = _mm_mulhi_epi16(x6, x7);
    __m128i x5 = x1;
    x1 = _mm_mulhi_epi16(x1, x2);
    __m128i x3 = Row_8188ce(out, 0x10);
    x5 = _mm_mulhi_epi16(x5, x7);
    __m128i x0 = Factor_8188ce(0x00);
    x4 = _mm_add_epi16(x4, x2);
    x6 = _mm_add_epi16(x6, x7);
    x2 = _mm_add_epi16(x2, x1);
    x1 = Row_8188ce(out, 0x70);
    x7 = _mm_add_epi16(x7, x5);
    x5 = x0;
    x0 = _mm_mulhi_epi16(x0, x3);
    x4 = _mm_adds_epi16(x4, x7);
    x5 = _mm_mulhi_epi16(x5, x1);
    x7 = Factor_8188ce(0x60);
    x6 = _mm_subs_epi16(x6, x2);
    x0 = _mm_add_epi16(x0, x3);
    x3 = _mm_mulhi_epi16(x3, x7);
    x2 = Row_8188ce(out, 0x20);
    x7 = _mm_mulhi_epi16(x7, x1);
    x5 = _mm_add_epi16(x5, x1);
    x1 = x2;
    x2 = _mm_mulhi_epi16(x2, Factor_8188ce(0x10));
    x3 = _mm_subs_epi16(x3, x5);
    x5 = Row_8188ce(out, 0x60);
    x0 = _mm_adds_epi16(x0, x7);
    x7 = x5;
    x0 = _mm_subs_epi16(x0, x4);
    x5 = _mm_mulhi_epi16(x5, Factor_8188ce(0x10));
    x2 = _mm_add_epi16(x2, x1);
    x1 = _mm_mulhi_epi16(x1, Factor_8188ce(0x50));
    x4 = _mm_adds_epi16(x4, x4);
    x4 = _mm_adds_epi16(x4, x0);
    x3 = _mm_subs_epi16(x3, x6);
    x5 = _mm_add_epi16(x5, x7);
    x6 = _mm_adds_epi16(x6, x6);
    x7 = _mm_mulhi_epi16(x7, Factor_8188ce(0x50));
    x6 = _mm_adds_epi16(x6, x3);
    Put_8188ce(out, 0x10, x4);
    x1 = _mm_subs_epi16(x1, x5);
    x4 = Factor_8188ce(0x30);
    x5 = x3;
    x3 = _mm_mulhi_epi16(x3, x4);
    x7 = _mm_adds_epi16(x7, x2);
    Put_8188ce(out, 0x20, x6);
    x2 = x0;
    x6 = Row_8188ce(out, 0x00);
    x0 = _mm_mulhi_epi16(x0, x4);
    x5 = _mm_add_epi16(x5, x3);
    x3 = Row_8188ce(out, 0x40);
    x5 = _mm_subs_epi16(x5, x1);
    x2 = _mm_add_epi16(x2, x0);
    x6 = _mm_subs_epi16(x6, x3);
    x0 = x6;
    x6 = _mm_mulhi_epi16(x6, x4);
    x3 = _mm_adds_epi16(x3, x3);
    x1 = _mm_adds_epi16(x1, x1);
    x3 = _mm_adds_epi16(x3, x0);
    x1 = _mm_adds_epi16(x1, x5);
    x4 = _mm_mulhi_epi16(x4, x3);
    x6 = _mm_add_epi16(x6, x0);
    x6 = _mm_subs_epi16(x6, x2);
    x2 = _mm_adds_epi16(x2, x2);
    x0 = Row_8188ce(out, 0x10);
    x2 = _mm_adds_epi16(x2, x6);
    x4 = _mm_add_epi16(x4, x3);
    Finish_8188ce<kLast>(out, x0, x1, x2, x4, x5, x6, x7);
}

// The pass of 0x00818DC7 over rows 0..3 only, rows 4..7 taken as zero
// (0x00818E14..0x00818F50, the second from 0x0081903C): the products of
// rows 5 and 7 drop out, row 3's odd part is negated from zero (`pxor`;
// `psubsw`), and row 0 alone gives both even halves.
template <bool kLast>
__attribute__((target("sse2"))) inline void Pass4_818dc7(short* out) {
    __m128i x2 = Row_8188ce(out, 0x30);
    __m128i x6 = Factor_8188ce(0x20);
    __m128i x4 = x2;
    x4 = _mm_mulhi_epi16(x4, x6);
    __m128i x1 = Factor_8188ce(0x40);
    x1 = _mm_mulhi_epi16(x1, x2);
    __m128i x3 = Row_8188ce(out, 0x10);
    __m128i x0 = Factor_8188ce(0x00);
    x4 = _mm_add_epi16(x4, x2);
    __m128i x7 = Factor_8188ce(0x60);
    x2 = _mm_add_epi16(x2, x1);
    x0 = _mm_mulhi_epi16(x0, x3);
    x6 = _mm_setzero_si128();
    x6 = _mm_subs_epi16(x6, x2);
    x0 = _mm_add_epi16(x0, x3);
    x3 = _mm_mulhi_epi16(x3, x7);
    x2 = Row_8188ce(out, 0x20);
    x1 = x2;
    x2 = _mm_mulhi_epi16(x2, Factor_8188ce(0x10));
    x0 = _mm_subs_epi16(x0, x4);
    x2 = _mm_add_epi16(x2, x1);
    x1 = _mm_mulhi_epi16(x1, Factor_8188ce(0x50));
    x4 = _mm_adds_epi16(x4, x4);
    x4 = _mm_adds_epi16(x4, x0);
    x3 = _mm_subs_epi16(x3, x6);
    x6 = _mm_adds_epi16(x6, x6);
    x6 = _mm_adds_epi16(x6, x3);
    Put_8188ce(out, 0x10, x4);
    x4 = Factor_8188ce(0x30);
    __m128i x5 = x3;
    x3 = _mm_mulhi_epi16(x3, x4);
    x7 = x2;
    Put_8188ce(out, 0x20, x6);
    x2 = x0;
    x6 = Row_8188ce(out, 0x00);
    x0 = _mm_mulhi_epi16(x0, x4);
    x5 = _mm_add_epi16(x5, x3);
    x5 = _mm_subs_epi16(x5, x1);
    x2 = _mm_add_epi16(x2, x0);
    x0 = x6;
    x6 = _mm_mulhi_epi16(x6, x4);
    x1 = _mm_adds_epi16(x1, x1);
    x1 = _mm_adds_epi16(x1, x5);
    x6 = _mm_add_epi16(x6, x0);
    x4 = x6;
    x6 = _mm_subs_epi16(x6, x2);
    x2 = _mm_adds_epi16(x2, x2);
    x0 = Row_8188ce(out, 0x10);
    x2 = _mm_adds_epi16(x2, x6);
    Finish_8188ce<kLast>(out, x0, x1, x2, x4, x5, x6, x7);
}

// The transpose between the passes (0x00818AF5..0x00818BD8 and
// 0x00818F54..0x00819037); row 6 holds a partial result in between.
__attribute__((target("sse2"))) inline void Transpose_8188ce(short* out) {
    __m128i x4 = Row_8188ce(out, 0x40);
    __m128i x0 = Row_8188ce(out, 0x50);
    __m128i x5 = x4;
    x4 = _mm_unpacklo_epi16(x4, x0);
    x5 = _mm_unpackhi_epi16(x5, x0);
    __m128i x6 = Row_8188ce(out, 0x60);
    x0 = Row_8188ce(out, 0x70);
    __m128i x7 = x6;
    x6 = _mm_unpacklo_epi16(x6, x0);
    x7 = _mm_unpackhi_epi16(x7, x0);
    __m128i x3 = x4;
    x4 = _mm_unpacklo_epi32(x4, x6);
    x3 = _mm_unpackhi_epi32(x3, x6);
    Put_8188ce(out, 0x60, x3);
    x6 = x5;
    x5 = _mm_unpacklo_epi32(x5, x7);
    x6 = _mm_unpackhi_epi32(x6, x7);
    x0 = Row_8188ce(out, 0x00);
    __m128i x1 = Row_8188ce(out, 0x10);
    x7 = x0;
    x0 = _mm_unpacklo_epi16(x0, x1);
    x7 = _mm_unpackhi_epi16(x7, x1);
    __m128i x2 = Row_8188ce(out, 0x20);
    x3 = Row_8188ce(out, 0x30);
    x1 = x2;
    x2 = _mm_unpacklo_epi16(x2, x3);
    x1 = _mm_unpackhi_epi16(x1, x3);
    x3 = x0;
    x0 = _mm_unpacklo_epi32(x0, x2);
    x3 = _mm_unpackhi_epi32(x3, x2);
    x2 = x7;
    x2 = _mm_unpacklo_epi32(x2, x1);
    x7 = _mm_unpackhi_epi32(x7, x1);
    x1 = x0;
    x0 = _mm_unpacklo_epi64(x0, x4);
    x1 = _mm_unpackhi_epi64(x1, x4);
    Put_8188ce(out, 0x00, x0);
    Put_8188ce(out, 0x10, x1);
    x0 = Row_8188ce(out, 0x60);
    x1 = x3;
    x1 = _mm_unpacklo_epi64(x1, x0);
    x3 = _mm_unpackhi_epi64(x3, x0);
    x4 = x2;
    x4 = _mm_unpacklo_epi64(x4, x5);
    x2 = _mm_unpackhi_epi64(x2, x5);
    Put_8188ce(out, 0x20, x1);
    Put_8188ce(out, 0x30, x3);
    Put_8188ce(out, 0x40, x4);
    Put_8188ce(out, 0x50, x2);
    x5 = x7;
    x5 = _mm_unpacklo_epi64(x5, x6);
    x7 = _mm_unpackhi_epi64(x7, x6);
    Put_8188ce(out, 0x60, x5);
    Put_8188ce(out, 0x70, x7);
}

}  // namespace

// 0x008188CE, 1273 bytes. The full transform: all eight rows dequantised
// (loads and stores interleaved as in the original: rows 0..3 loaded,
// 0..1 stored, 4..5 loaded, 2..3 stored, 6..7 loaded, 4..7 stored).
__attribute__((target("sse2"))) void InverseTransform8_8188ce(
    const short* coefficients, const short* factors, short* output) {
    const __m128i d0 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x00),
                        Row_8188ce(factors, 0x00));
    const __m128i d1 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x10),
                        Row_8188ce(factors, 0x10));
    const __m128i d2 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x20),
                        Row_8188ce(factors, 0x20));
    const __m128i d3 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x30),
                        Row_8188ce(factors, 0x30));
    Put_8188ce(output, 0x00, d0);
    Put_8188ce(output, 0x10, d1);
    const __m128i d4 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x40),
                        Row_8188ce(factors, 0x40));
    const __m128i d5 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x50),
                        Row_8188ce(factors, 0x50));
    Put_8188ce(output, 0x20, d2);
    Put_8188ce(output, 0x30, d3);
    const __m128i d6 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x60),
                        Row_8188ce(factors, 0x60));
    const __m128i d7 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x70),
                        Row_8188ce(factors, 0x70));
    Put_8188ce(output, 0x40, d4);
    Put_8188ce(output, 0x50, d5);
    Put_8188ce(output, 0x60, d6);
    Put_8188ce(output, 0x70, d7);
    Pass8_8188ce<false>(output);
    Transpose_8188ce(output);
    Pass8_8188ce<true>(output);
}

// 0x00818DC7, 1025 bytes. The form for coefficients within the first four
// rows: rows 0..3 dequantised (loaded, then stored), rows 4..7 of `output`
// neither written nor read before the first pass writes them; both passes
// read rows 0..3 only.
__attribute__((target("sse2"))) void InverseTransform4_818dc7(
    const short* coefficients, const short* factors, short* output) {
    const __m128i d0 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x00),
                        Row_8188ce(factors, 0x00));
    const __m128i d1 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x10),
                        Row_8188ce(factors, 0x10));
    const __m128i d2 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x20),
                        Row_8188ce(factors, 0x20));
    const __m128i d3 =
        _mm_mullo_epi16(Row_8188ce(coefficients, 0x30),
                        Row_8188ce(factors, 0x30));
    Put_8188ce(output, 0x00, d0);
    Put_8188ce(output, 0x10, d1);
    Put_8188ce(output, 0x20, d2);
    Put_8188ce(output, 0x30, d3);
    Pass4_818dc7<false>(output);
    Transpose_8188ce(output);
    Pass4_818dc7<true>(output);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008188ce, nfs::video::InverseTransform8_8188ce);
NFS_DIAGNOSTIC_CODE(0x008188ce, nfs::video::InverseTransform8_8188ce);
NFS_BIND_CODE(0x00818dc7, nfs::video::InverseTransform4_818dc7);
NFS_DIAGNOSTIC_CODE(0x00818dc7, nfs::video::InverseTransform4_818dc7);
