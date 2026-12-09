#include <mmintrin.h>

#include "core/hook.h"

// The MMX form of the table-driven horizontal edge filter 0x00803F29
// (video/filterrowedgeadaptive.cpp). 0x00801939 (video/decoderroutines.cpp)
// stores it in the slot 0x009C6AD8 for both of its MMX families. Belongs next
// to video/edgefiltersimd.cpp (0x00813DB1 and 0x00814596, the other two MMX
// edge filters, the second reading the same table block 0x0081455F fills). No
// `emms`: the MMX state is left to the caller, as there.

namespace nfs::video {
namespace {

// A dword at any byte address (`movd`).
using Word_8147bd = int __attribute__((may_alias, aligned(1)));

__attribute__((target("mmx"))) inline __m64 Load_8147bd(const void* at) {
    return *reinterpret_cast<const __m64*>(at);
}

// The four bytes of the dword at `at` as words (`movd`, `punpcklbw`
// against zero).
__attribute__((target("mmx"))) inline __m64 Quad_8147bd(
    const unsigned char* at) {
    return _mm_unpacklo_pi8(
        _mm_cvtsi32_si64(*reinterpret_cast<const Word_8147bd*>(at)),
        _mm_setzero_si64());
}

// Four words as four bytes with unsigned saturation, stored as a dword
// (`packuswb r,r`, `movd`).
__attribute__((target("mmx"))) inline void PutQuad_8147bd(unsigned char* at,
                                                           __m64 words) {
    *reinterpret_cast<Word_8147bd*>(at) =
        _mm_cvtsi64_si32(_mm_packs_pu16(words, words));
}

// The original reads rows 0 and -1 a second time (0x00814879, 0x00814880)
// with no store in between; the barrier keeps GCC from reusing the first
// read, so the loads and unpacks stay as many as the original's.
inline unsigned char* Again_8147bd(unsigned char* at) {
    __asm__("" : "+r"(at));
    return at;
}

// (3 * (a - c) + (b - d) + the words at +0x10) >> 3, arithmetic
// (0x008147EA..0x00814811 and 0x0081483A..0x0081487C).
__attribute__((target("mmx"))) inline __m64 Value_8147bd(
    __m64 a, __m64 b, __m64 c, __m64 d, const unsigned char* table) {
    __m64 across = _mm_sub_pi16(a, c);
    across = _mm_add_pi16(across, _mm_add_pi16(across, across));
    across = _mm_add_pi16(across, Load_8147bd(table + 0x10));
    return _mm_srai_pi16(_mm_add_pi16(_mm_sub_pi16(b, d), across), 0x3);
}

// The step for the four words of `value` (0x00814815..0x00814863 and
// 0x00814896..0x008148D6): sign(value) | the words of 1 at +0x8, times
// limit -us |limit - |value||, with the limit words at +0x0; the inner
// difference wraps (`psubw`), both magnitudes by `pxor` with the sign and
// `psubsw` of it.
__attribute__((target("mmx"))) inline __m64 Step_8147bd(
    __m64 value, const unsigned char* table) {
    const __m64 limit = Load_8147bd(table);
    const __m64 sign = _mm_srai_pi16(value, 0xf);
    const __m64 magnitude =
        _mm_subs_pi16(_mm_xor_si64(value, sign), sign);
    const __m64 unit = _mm_or_si64(sign, Load_8147bd(table + 0x8));
    __m64 distance = _mm_sub_pi16(limit, magnitude);
    const __m64 side = _mm_srai_pi16(distance, 0xf);
    distance = _mm_subs_pi16(_mm_xor_si64(distance, side), side);
    return _mm_mullo_pi16(_mm_subs_pu16(limit, distance), unit);
}

}  // namespace

// 0x008147BD, 314 bytes. Filters eight columns across a horizontal edge
// through the table block of 0x0081455F (limit words at +0x0, ones at
// +0x8, fours at +0x10), four columns at a time. `edge` is the first row
// below the edge; with a = row 0, b = row -2, c = row -1, d = row +1, the
// value is as in Value_8147bd, the step as in Step_8147bd, and row 0
// becomes a - step, row -1 c + step, both with unsigned saturation.
//
// Order of memory traffic, kept: rows 0, -1, -2 read as dwords and row +1
// as a qword (`movq` at 0x008147ED, low half used) for columns 0..3; the
// four rows of columns 4..7 read (0x0081480D..0x0081484C); rows 0 and -1
// of columns 0..3 read again (0x00814879, 0x00814880); row 0, then row -1
// of columns 0..3 written (0x00814899, 0x008148BD); rows 0 and -1 of
// columns 4..7 read again after those stores (0x008148CA, 0x008148D1) and
// written, row -1 first. The first word is not read. cdecl, four words,
// `ebp` frame, bare `ret`.
__attribute__((target("mmx"))) void FilterRowEdgeTable_8147bd(
    [[maybe_unused]] const void* context, unsigned char* edge, int stride,
    const unsigned char* table) {
    const int back = -stride;
    // 0x008147D3..0x0081480A: columns 0..3.
    const __m64 a = Quad_8147bd(edge);
    const __m64 c = Quad_8147bd(edge + back);
    const __m64 b = Quad_8147bd(edge + back * 2);
    const __m64 d =
        _mm_unpacklo_pi8(Load_8147bd(edge + stride), _mm_setzero_si64());
    const __m64 value = Value_8147bd(a, b, c, d, table);
    // 0x0081480D..0x0081487C: columns 4..7 read and their value.
    const __m64 a2 = Quad_8147bd(edge + 4);
    const __m64 c2 = Quad_8147bd(edge + back + 4);
    const __m64 b2 = Quad_8147bd(edge + back * 2 + 4);
    const __m64 d2 = Quad_8147bd(edge + stride + 4);
    const __m64 step = Step_8147bd(value, table);
    const __m64 value2 = Value_8147bd(a2, b2, c2, d2, table);
    // 0x00814879..0x008148BD: columns 0..3 written.
    edge = Again_8147bd(edge);
    const __m64 below = _mm_sub_pi16(Quad_8147bd(edge), step);
    const __m64 above = _mm_add_pi16(Quad_8147bd(edge + back), step);
    PutQuad_8147bd(edge, below);
    const __m64 step2 = Step_8147bd(value2, table);
    PutQuad_8147bd(edge + back, above);
    // 0x008148CA..0x008148F0: columns 4..7 written.
    const __m64 below2 = Quad_8147bd(edge + 4);
    const __m64 above2 = Quad_8147bd(edge + back + 4);
    PutQuad_8147bd(edge + back + 4, _mm_add_pi16(above2, step2));
    PutQuad_8147bd(edge + 4, _mm_sub_pi16(below2, step2));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008147bd, nfs::video::FilterRowEdgeTable_8147bd);
NFS_DIAGNOSTIC_CODE(0x008147bd, nfs::video::FilterRowEdgeTable_8147bd);
