#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// The MMX edge filters of the movie decoder's loop filter. 0x00801939
// (video/decoderroutines.cpp) stores them in the slots 0x009C6AE0 and
// 0x009C6AB8; the plain forms of the same slots are 0x0080639A and
// 0x00803ED8 (video/filterrowedgeadaptive.cpp and its neighbours). None
// executes `emms`: the MMX state is left to the caller. Belongs next to
// video/loopfilterframe.cpp, which drives the filter over a frame.

namespace nfs::video {
namespace {

__attribute__((target("mmx"))) inline __m64 Load_813db1(const void* at) {
    return *reinterpret_cast<const __m64*>(at);
}

__attribute__((target("mmx"))) inline void Store_813db1(void* at,
                                                         __m64 value) {
    *reinterpret_cast<__m64*>(at) = value;
}

// The bytes of `row` as words, low four (`punpcklbw` against zero).
__attribute__((target("mmx"))) inline __m64 Low_813db1(__m64 row) {
    return _mm_unpacklo_pi8(row, _mm_setzero_si64());
}

// The same, high four (`punpckhbw`).
__attribute__((target("mmx"))) inline __m64 High_813db1(__m64 row) {
    return _mm_unpackhi_pi8(row, _mm_setzero_si64());
}

// 0x00813EAA..0x00813EF6: a filter value clipped by the limit. `value`
// becomes its sign (`psraw 15`) or-ed with the words of 1 at 0x008C5A30;
// its magnitude (`pxor` with the sign, `psubsw` the sign) is folded
// against the limit: limit -us |limit - magnitude| (both `psubusw` ways,
// `por`, then `psubusw` again); the product (`pmullw`) is the answer.
__attribute__((target("mmx"))) inline __m64 Clip_813db1(__m64 value,
                                                         __m64 limit) {
    const __m64 sign = _mm_srai_pi16(value, 0xf);
    __m64 magnitude = _mm_xor_si64(value, sign);
    magnitude = _mm_subs_pi16(magnitude, sign);
    const __m64 unit = _mm_or_si64(sign, Load_813db1(
        reinterpret_cast<const void*>(NFS_AT(rdata_008C5A30))));
    const __m64 distance = _mm_or_si64(_mm_subs_pu16(magnitude, limit),
                                       _mm_subs_pu16(limit, magnitude));
    return _mm_mullo_pi16(unit, _mm_subs_pu16(limit, distance));
}

// A dword or a word at any byte address (`movd`, `mov WORD PTR`).
using Word_814596 = int __attribute__((may_alias, aligned(1)));
using Half_814596 = unsigned short __attribute__((may_alias, aligned(1)));

// Four bytes of a line from `at` + 0 on, in the order the transposition
// wants them: the dword at `at` - 2 shifted right by 16 (`psrld`) keeps
// bytes +0 and +1, interleaved by words (`punpcklwd`) with the dword at
// `at` + 2, so the low four bytes are +0..+3.
__attribute__((target("mmx"))) inline __m64 Line_814596(
    const unsigned char* at) {
    __m64 left = _mm_cvtsi32_si64(*reinterpret_cast<const Word_814596*>(at - 2));
    left = _mm_srli_pi32(left, 0x10);
    const __m64 right =
        _mm_cvtsi32_si64(*reinterpret_cast<const Word_814596*>(at + 2));
    return _mm_unpacklo_pi16(left, right);
}

// The low four bytes of the dword at `at` as words.
__attribute__((target("mmx"))) inline __m64 Column_814596(
    const unsigned char* at) {
    return Low_813db1(
        _mm_cvtsi32_si64(*reinterpret_cast<const Word_814596*>(at)));
}

// 0x008146A1..0x008146E9 (and 0x00814723..0x00814774): the step for the
// four words of `value`, clipped by the limit words at +0x0 of the table:
// sign(value) | the words of 1 at +0x8, times limit -us |limit - |value||
// (the inner difference `psubw`, wrapping; both magnitudes by `pxor` with
// the sign and `psubsw` of it).
__attribute__((target("mmx"))) inline __m64 Step_814596(
    __m64 value, const unsigned char* table) {
    const __m64 limit = Load_813db1(table);
    __m64 sign = _mm_srai_pi16(value, 0xf);
    const __m64 magnitude =
        _mm_subs_pi16(_mm_xor_si64(value, sign), sign);
    const __m64 unit = _mm_or_si64(sign, Load_813db1(table + 0x8));
    __m64 distance = _mm_sub_pi16(limit, magnitude);
    sign = _mm_srai_pi16(distance, 0xf);
    distance = _mm_subs_pi16(_mm_xor_si64(distance, sign), sign);
    return _mm_mullo_pi16(_mm_subs_pu16(limit, distance), unit);
}

// Writes bytes +1 and +2 of four lines from the eight bytes `pairs`
// (+1 and +2 of the first line lowest), a word per line (`movd` to a
// general register, `shr 16`, `psrlq 32`).
__attribute__((target("mmx"))) inline void PutPairs_814596(
    unsigned char* at, int stride, __m64 pairs) {
    unsigned both = static_cast<unsigned>(_mm_cvtsi64_si32(pairs));
    *reinterpret_cast<Half_814596*>(at + 1) =
        static_cast<unsigned short>(both);
    both >>= 0x10;
    *reinterpret_cast<Half_814596*>(at + stride + 1) =
        static_cast<unsigned short>(both);
    pairs = _mm_srli_si64(pairs, 0x20);
    both = static_cast<unsigned>(_mm_cvtsi64_si32(pairs));
    *reinterpret_cast<Half_814596*>(at + stride * 2 + 1) =
        static_cast<unsigned short>(both);
    both >>= 0x10;
    *reinterpret_cast<Half_814596*>(at + stride * 3 + 1) =
        static_cast<unsigned short>(both);
}

}  // namespace

// 0x00813DB1, 424 bytes. Filters eight columns across a horizontal edge
// (MMX form of 0x0080639A). `edge` is the first row below the edge; with
// A = row 0, B = row -2, C = row -1 and D = row +1:
//
// - the rough mask (0x00813DD4..0x00813E20): the byte differences B - C
//   and A - D (`psubb`, wrapping) compared signed against the bytes of
//   -1 at 0x008C5A10 and of 1 at 0x008C5A50 (`pcmpgtb` both ways), or-ed;
//   set where either difference is outside -1..1;
// - per word, f = (3 * (A - C) + ((B - D) where rough) + 4) >> 3
//   (0x00813E23..0x00813E9A, the words of 4 at 0x008C5A20, `psraw`);
// - the limit is the word the pointer at 0x009C67EC indexes by the
//   context's +0xC, broadcast to four words (`movd`, `punpcklwd`,
//   `punpckldq`); f is clipped as in Clip_813db1;
// - the clipped words packed with signed saturation (`packsswb`) are added
//   to C and taken from A with signed saturation, both in the signed
//   domain (`psubb`/`paddb` of the 0x80 bytes at 0x008C5A60); C, then A
//   stored;
// - half of the clipped words (`psraw 1`, `packsswb`) where the mask is
//   clear (`pandn`) are added to B and taken from D the same way, B and D
//   read again after the first two stores; B, then D stored.
//
// The load of 0x008C5A60 at 0x00813E19 is dead (overwritten at 0x00813E29)
// and is not repeated. cdecl, three words, bare `ret`.
__attribute__((target("mmx"))) void FilterRowEdge_813db1(
    const void* context, unsigned char* edge, int stride) {
    const int index = *reinterpret_cast<const int*>(
        static_cast<const unsigned char*>(context) + 0xc);
    const int limitWord =
        (*reinterpret_cast<const int* const*>(NFS_AT(bss_009C67EC)))[index];
    const int back = -stride;

    const __m64 a = Load_813db1(edge);
    const __m64 one = Load_813db1(reinterpret_cast<const void*>(NFS_AT(rdata_008C5A50)));
    const __m64 b = Load_813db1(edge + back * 2);
    const __m64 c = Load_813db1(edge + back);
    const __m64 minusOne =
        Load_813db1(reinterpret_cast<const void*>(NFS_AT(rdata_008C5A10)));
    __m64 outer = _mm_sub_pi8(b, c);
    __m64 rough = _mm_or_si64(_mm_cmpgt_pi8(outer, one),
                              _mm_cmpgt_pi8(minusOne, outer));
    const __m64 d = Load_813db1(edge + stride);
    __m64 inner = _mm_sub_pi8(a, d);
    inner = _mm_or_si64(_mm_cmpgt_pi8(inner, one),
                        _mm_cmpgt_pi8(minusOne, inner));
    rough = _mm_or_si64(rough, inner);

    // 0x00813E23..0x00813E82.
    __m64 low = _mm_sub_pi16(Low_813db1(a), Low_813db1(c));
    low = _mm_add_pi16(low, _mm_add_pi16(low, low));
    __m64 high = _mm_sub_pi16(High_813db1(a), High_813db1(c));
    high = _mm_add_pi16(high, _mm_add_pi16(high, high));
    const __m64 lowMask =
        _mm_srai_pi16(_mm_unpacklo_pi8(_mm_setzero_si64(), rough), 0x8);
    const __m64 highMask =
        _mm_srai_pi16(_mm_unpackhi_pi8(_mm_setzero_si64(), rough), 0x8);
    outer = _mm_sub_pi16(Low_813db1(b), Low_813db1(d));
    low = _mm_add_pi16(low, _mm_and_si64(outer, lowMask));
    outer = _mm_sub_pi16(High_813db1(b), High_813db1(d));
    high = _mm_add_pi16(_mm_and_si64(outer, highMask), high);
    const __m64 four =
        Load_813db1(reinterpret_cast<const void*>(NFS_AT(rdata_008C5A20)));
    low = _mm_srai_pi16(_mm_add_pi16(low, four), 0x3);
    high = _mm_srai_pi16(_mm_add_pi16(high, four), 0x3);

    __m64 limit = _mm_cvtsi32_si64(limitWord);
    limit = _mm_unpacklo_pi16(limit, limit);
    limit = _mm_unpacklo_pi32(limit, limit);
    low = Clip_813db1(low, limit);
    high = Clip_813db1(high, limit);

    // 0x00813EF9..0x00813F2B.
    const __m64 bias =
        Load_813db1(reinterpret_cast<const void*>(NFS_AT(rdata_008C5A60)));
    const __m64 full = _mm_packs_pi16(low, high);
    __m64 above = _mm_sub_pi8(Load_813db1(edge + back), bias);
    __m64 below = _mm_sub_pi8(Load_813db1(edge), bias);
    above = _mm_add_pi8(_mm_adds_pi8(above, full), bias);
    below = _mm_add_pi8(_mm_subs_pi8(below, full), bias);
    Store_813db1(edge + back, above);
    Store_813db1(edge, below);

    // 0x00813F23..0x00813F52.
    const __m64 half = _mm_andnot_si64(
        rough,
        _mm_packs_pi16(_mm_srai_pi16(low, 0x1), _mm_srai_pi16(high, 0x1)));
    __m64 far = _mm_sub_pi8(Load_813db1(edge + back * 2), bias);
    __m64 next = _mm_sub_pi8(Load_813db1(edge + stride), bias);
    far = _mm_add_pi8(_mm_adds_pi8(far, half), bias);
    Store_813db1(edge + back * 2, far);
    next = _mm_add_pi8(_mm_subs_pi8(next, half), bias);
    Store_813db1(edge + stride, next);
}

// 0x00814596, 551 bytes. Filters eight lines across a vertical edge (MMX
// form of 0x00803ED8): with p1, p0, q0, q1 the bytes +0..+3 of a line, p0
// and q0 become p0 + step and q0 - step, with unsigned saturation, where
// the step is ((q0 - p0) * 3 + p1 - q1 + words at +0x10) >> 3 clipped as
// in Step_814596. `table` is the block 0x0081455F fills (limit, ones,
// fours) and its bytes +0x18..+0x37 are the scratch for the transposed
// lines: +0x18 and +0x20 get lines 0..3 as p1|p0 and q0|q1 columns, +0x28
// and +0x30 lines 4..7; q1 of lines 4..7 is read back as the qword at
// +0x34 and p0/q0 of lines 0..3 and 4..7 as the dwords at +0x1C, +0x20,
// +0x2C and +0x30. Lines 0..3 are written (0x0081472D..0x00814765) before
// the step of lines 4..7 is clipped. The first word is not read. cdecl,
// four words, bare `ret`.
__attribute__((target("mmx"))) void FilterColumnEdge_814596(
    [[maybe_unused]] const void* context, unsigned char* line, int stride,
    unsigned char* table) {
    const int three = stride * 2 + stride;
    // 0x008145A6..0x0081460A: lines 0..3 transposed.
    const __m64 first = _mm_unpacklo_pi8(Line_814596(line),
                                         Line_814596(line + stride));
    const __m64 second = _mm_unpacklo_pi8(Line_814596(line + stride * 2),
                                          Line_814596(line + three));
    const __m64 outer = _mm_unpacklo_pi16(first, second);
    const __m64 inner = _mm_unpackhi_pi16(first, second);
    unsigned char* const lower = line + stride * 4;
    Store_813db1(table + 0x18, outer);
    Store_813db1(table + 0x20, inner);
    // 0x0081460E..0x00814683: the value for lines 0..3.
    __m64 value = _mm_sub_pi16(Low_813db1(inner),
                               Low_813db1(_mm_srli_si64(outer, 0x20)));
    value = _mm_add_pi16(value, _mm_add_pi16(value, value));
    value = _mm_add_pi16(value, Load_813db1(table + 0x10));
    value = _mm_add_pi16(_mm_sub_pi16(Low_813db1(outer),
                                      Low_813db1(_mm_srli_si64(inner,
                                                               0x20))),
                         value);
    value = _mm_srai_pi16(value, 0x3);
    // 0x00814612..0x0081469D: lines 4..7 transposed.
    const __m64 third = _mm_unpacklo_pi8(Line_814596(lower),
                                         Line_814596(lower + stride));
    const __m64 fourth = _mm_unpacklo_pi8(Line_814596(lower + stride * 2),
                                          Line_814596(lower + three));
    const __m64 innerLow = _mm_unpackhi_pi16(third, fourth);
    Store_813db1(table + 0x30, innerLow);
    const __m64 outerLow = _mm_unpacklo_pi16(third, fourth);
    Store_813db1(table + 0x28, outerLow);
    const __m64 step = Step_814596(value, table);
    // 0x008146B5..0x00814703: the value for lines 4..7.
    __m64 later = _mm_sub_pi16(Low_813db1(innerLow),
                               Low_813db1(_mm_srli_si64(outerLow, 0x20)));
    later = _mm_add_pi16(later, _mm_add_pi16(later, later));
    later = _mm_add_pi16(later, Load_813db1(table + 0x10));
    later = _mm_add_pi16(_mm_sub_pi16(Low_813db1(outerLow),
                                      Low_813db1(Load_813db1(table + 0x34))),
                         later);
    later = _mm_srai_pi16(later, 0x3);
    // 0x008146FF..0x00814765: lines 0..3 written.
    __m64 q0 = _mm_sub_pi16(Column_814596(table + 0x20), step);
    __m64 p0 = _mm_add_pi16(Column_814596(table + 0x1c), step);
    q0 = _mm_packs_pu16(q0, q0);
    p0 = _mm_packs_pu16(p0, p0);
    PutPairs_814596(line, stride, _mm_unpacklo_pi8(p0, q0));
    // 0x0081476D..0x008147B5: lines 4..7.
    const __m64 lateStep = Step_814596(later, table);
    q0 = Column_814596(table + 0x30);
    p0 = _mm_add_pi16(Column_814596(table + 0x2c), lateStep);
    q0 = _mm_sub_pi16(q0, lateStep);
    p0 = _mm_packs_pu16(p0, p0);
    q0 = _mm_packs_pu16(q0, q0);
    PutPairs_814596(lower, stride, _mm_unpacklo_pi8(p0, q0));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00813db1, nfs::video::FilterRowEdge_813db1);
NFS_DIAGNOSTIC_CODE(0x00813db1, nfs::video::FilterRowEdge_813db1);
NFS_BIND_CODE(0x00814596, nfs::video::FilterColumnEdge_814596);
NFS_DIAGNOSTIC_CODE(0x00814596, nfs::video::FilterColumnEdge_814596);
