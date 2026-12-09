#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// The MMX row scalers and row fillers of the movie decoder, which
// 0x00801939 (video/decoderroutines.cpp) stores in the slots 0x009C6A9C,
// 0x009C6ACC, 0x009C6A78 and 0x009C6A8C, and ScalePlane_7ff6f0
// (video/scaleplane.cpp) calls through them: a scaler as (source,
// sourceWidth, target, targetWidth), a filler as (target, stride, width).
// The plain forms are video/planescalers.cpp. None executes `emms`: the
// MMX state is left to the caller. Belongs next to video/clampplane.cpp,
// which holds the MMX filler 0x00813A2F of the same set.

namespace nfs::video {

namespace {

// A dword stored at any byte address (`movd [r],mm` / `mov [r],r32`).
using Word_8133d8 = unsigned __attribute__((may_alias, aligned(1)));

__attribute__((target("mmx"))) inline __m64 Load_8133d8(
    const unsigned char* at) {
    return *reinterpret_cast<const __m64*>(at);
}

__attribute__((target("mmx"))) inline __m64 Constant_8133d8(
    unsigned address) {
    return *reinterpret_cast<const __m64*>(address);
}

__attribute__((target("mmx"))) inline void StoreLow_8133d8(
    unsigned char* at, __m64 value) {
    *reinterpret_cast<Word_8133d8*>(at) =
        static_cast<unsigned>(_mm_cvtsi64_si32(value));
}

// Eight bytes `a` and the eight to their right `b`: the rounded means
// (a + b + 1) >> 1 (the words of 1 at 0x008C59B0, `psraw`), packed, and
// interleaved after `a` (`punpcklbw`/`punpckhbw`) into sixteen bytes.
__attribute__((target("mmx"))) inline void Double_813a4e(
    unsigned char* target, __m64 a, __m64 b, __m64 one, __m64 zero) {
    __m64 low = _mm_add_pi16(_mm_unpacklo_pi8(a, zero),
                             _mm_unpacklo_pi8(b, zero));
    low = _mm_add_pi16(low, one);
    __m64 high = _mm_add_pi16(_mm_unpackhi_pi8(a, zero),
                              _mm_unpackhi_pi8(b, zero));
    high = _mm_add_pi16(high, one);
    low = _mm_srai_pi16(low, 0x1);
    high = _mm_srai_pi16(high, 0x1);
    const __m64 means = _mm_packs_pu16(low, high);
    *reinterpret_cast<__m64*>(target) = _mm_unpacklo_pi8(a, means);
    *reinterpret_cast<__m64*>(target + 8) = _mm_unpackhi_pi8(a, means);
}

// Four output bytes between four and four input bytes: `a` times `left`
// plus `b` times `right` (`pmullw`, `paddw`), plus the words of 0x80 at
// 0x008C59A0, shifted right logically by 8 and packed against zero.
__attribute__((target("mmx"))) inline __m64 Blend_8133d8(
    __m64 a, __m64 b, __m64 left, __m64 right, __m64 round, __m64 zero) {
    __m64 sum = _mm_add_pi16(_mm_mullo_pi16(a, left),
                             _mm_mullo_pi16(b, right));
    sum = _mm_add_pi16(sum, round);
    sum = _mm_srli_pi16(sum, 0x8);
    return _mm_packs_pu16(sum, zero);
}

}  // namespace

// 0x008139D9, 86 bytes. The MMX form of 0x007FEF4F: the row at target +
// stride gets the rounded mean (a + b + 1) >> 1 (the words of 1 at
// 0x008C59B0, `psraw`) of the rows at target and at target + 2 * stride,
// eight bytes a turn; the first turn unconditional, then `sub edx,8; jg`
// (signed: again while more than eight were left). cdecl, three words,
// bare `ret`.
__attribute__((target("mmx"))) void FillMiddleRow_8139d9(
    unsigned char* target, int stride, int width) {
    const __m64 zero = _mm_setzero_si64();
    bool again;
    do {
        const __m64 above = Load_8133d8(target);
        const __m64 below = Load_8133d8(target + stride * 2);
        const __m64 one = Constant_8133d8(NFS_AT(rdata_008C59B0));
        __m64 low = _mm_add_pi16(_mm_unpacklo_pi8(above, zero),
                                 _mm_unpacklo_pi8(below, zero));
        low = _mm_add_pi16(low, one);
        __m64 high = _mm_add_pi16(_mm_unpackhi_pi8(above, zero),
                                  _mm_unpackhi_pi8(below, zero));
        low = _mm_srai_pi16(low, 0x1);
        high = _mm_add_pi16(high, one);
        high = _mm_srai_pi16(high, 0x1);
        *reinterpret_cast<__m64*>(target + stride) =
            _mm_packs_pu16(low, high);
        target += 8;
        again = width > 8;
        width -= 8;
    } while (again);
}

// 0x00813A4E, 193 bytes. The MMX form of 0x007FEF19, doubling a row:
// eight source bytes a turn, each followed by the rounded mean with its
// right neighbour, sixteen target bytes; the first turn unconditional,
// then `sub ecx,8; cmp ecx,8; jg` (signed). The last eight source bytes
// take their own last byte as the right neighbour of the last (`psrlq`
// by 8, the top byte put back by `psrlq`/`psllq` by 56 and `por`). The
// target width is not read. cdecl, four words, bare `ret`.
__attribute__((target("mmx"))) void DoubleRow_813a4e(
    const unsigned char* source, int sourceWidth, unsigned char* target,
    [[maybe_unused]] int targetWidth) {
    const __m64 zero = _mm_setzero_si64();
    const __m64 one = Constant_8133d8(NFS_AT(rdata_008C59B0));
    do {
        Double_813a4e(target, Load_8133d8(source), Load_8133d8(source + 1),
                      one, zero);
        source += 8;
        target += 0x10;
        sourceWidth -= 8;
    } while (sourceWidth > 8);
    const __m64 last = Load_8133d8(source);
    const __m64 top = _mm_slli_si64(_mm_srli_si64(last, 0x38), 0x38);
    const __m64 right = _mm_or_si64(_mm_srli_si64(last, 0x8), top);
    Double_813a4e(target, last, right, one, zero);
}

// 0x008133D8, 232 bytes. Scales a row 8 to 10: per eight source bytes a
// (and the eight from +1, b) ten target bytes -- a0, four blends of a0..3
// and b0..3, a4, four blends of a4..7 and b4..7, the blend weights the
// words at 0x008C59D0 (for a) and 0x008C59C0 (for b) out of 256. The
// stores overlap and go in the original's order: the low dword of a at
// +0, the low dword of a's high half as words (a4, 0, a5, 0) at +5, the
// first blends at +1, the second at +6. The loop runs while the source
// cursor, stepped by 8 first, is below source + width - 8 (`cmp; jl`,
// signed; first turn unconditional). The last eight bytes take b7 = a7
// (b = a >> 8, its byte 6 put back at 7 through the mask at 0x008C59E0).
// The target width is not read. cdecl, four words, bare `ret`.
__attribute__((target("mmx"))) void ScaleRow_8133d8(
    const unsigned char* source, int sourceWidth, unsigned char* target,
    [[maybe_unused]] int targetWidth) {
    const unsigned char* const end = source + sourceWidth - 8;
    const __m64 left = Constant_8133d8(NFS_AT(rdata_008C59D0));
    const __m64 right = Constant_8133d8(NFS_AT(rdata_008C59C0));
    const __m64 round = Constant_8133d8(NFS_AT(rdata_008C59A0));
    const __m64 zero = _mm_setzero_si64();
    do {
        const __m64 a = Load_8133d8(source);
        const __m64 b = Load_8133d8(source + 1);
        StoreLow_8133d8(target, a);
        const __m64 aHigh = _mm_unpackhi_pi8(a, zero);
        StoreLow_8133d8(target + 5, aHigh);
        StoreLow_8133d8(target + 1,
                        Blend_8133d8(_mm_unpacklo_pi8(a, zero),
                                     _mm_unpacklo_pi8(b, zero), left, right,
                                     round, zero));
        target += 0xa;
        source += 8;
        StoreLow_8133d8(target - 4,
                        Blend_8133d8(aHigh, _mm_unpackhi_pi8(b, zero), left,
                                     right, round, zero));
    } while (reinterpret_cast<int>(source) < reinterpret_cast<int>(end));
    const __m64 a = Load_8133d8(source);
    __m64 b = _mm_srli_si64(a, 0x8);
    const __m64 kept =
        _mm_slli_si64(_mm_and_si64(Constant_8133d8(NFS_AT(rdata_008C59E0)), b), 0x8);
    b = _mm_or_si64(b, kept);
    StoreLow_8133d8(target, a);
    const __m64 aHigh = _mm_unpackhi_pi8(a, zero);
    StoreLow_8133d8(target + 5, aHigh);
    StoreLow_8133d8(target + 1,
                    Blend_8133d8(_mm_unpacklo_pi8(a, zero),
                                 _mm_unpacklo_pi8(b, zero), left, right,
                                 round, zero));
    StoreLow_8133d8(target + 6,
                    Blend_8133d8(aHigh, _mm_unpackhi_pi8(b, zero), left,
                                 right, round, zero));
}

// 0x0081330E, 202 bytes. Scales a row 3 to 5: per three source bytes x0
// x1 x2 (read as a dword x0..x3) five target bytes -- x0 and four blends
// of the bytes (x0, x1, x1, x2) with (x1, x2, x2, x3), weighted by the
// words at 0x008C5A00 and 0x008C59F0 out of 256. The bytes are arranged
// in general registers: (x0, x1, x1, x2) is stored whole at +0 and the
// blends over +1..+4 after it. The loop runs while the source cursor,
// stepped by 3 first, is below source + width - 3 (`cmp; jl`, signed;
// first turn unconditional). The last three take (x1, x2, x2, x2) as the
// right-hand bytes. The target width is not read. cdecl, four words,
// bare `ret`.
__attribute__((target("mmx"))) void ScaleRow_81330e(
    const unsigned char* source, int sourceWidth, unsigned char* target,
    [[maybe_unused]] int targetWidth) {
    const unsigned char* const end = source + sourceWidth - 3;
    const __m64 left = Constant_8133d8(NFS_AT(rdata_008C5A00));
    const __m64 right = Constant_8133d8(NFS_AT(rdata_008C59F0));
    const __m64 round = Constant_8133d8(NFS_AT(rdata_008C59A0));
    const __m64 zero = _mm_setzero_si64();
    do {
        const unsigned word =
            *reinterpret_cast<const Word_8133d8*>(source);
        const unsigned middle = (word & 0xffff00u) >> 8;
        const unsigned upper = word & 0xffff0000u;
        const unsigned lower = word ^ upper;
        const unsigned b = upper | middle;
        const unsigned a = (middle << 16) | lower;
        *reinterpret_cast<Word_8133d8*>(target) = a;
        source += 3;
        target += 5;
        StoreLow_8133d8(
            target - 4,
            Blend_8133d8(
                _mm_unpacklo_pi8(_mm_cvtsi32_si64(static_cast<int>(a)),
                                 zero),
                _mm_unpacklo_pi8(_mm_cvtsi32_si64(static_cast<int>(b)),
                                 zero),
                left, right, round, zero));
    } while (reinterpret_cast<int>(source) < reinterpret_cast<int>(end));
    const unsigned word = *reinterpret_cast<const Word_8133d8*>(source);
    const unsigned middle = (word & 0xffff00u) >> 8;
    const unsigned upper = word & 0xffff0000u;
    const unsigned lower = word ^ upper;
    const unsigned b = (((upper | middle) << 8) & 0xffff0000u) | middle;
    const unsigned a = (middle << 16) | lower;
    *reinterpret_cast<Word_8133d8*>(target) = a;
    StoreLow_8133d8(
        target + 1,
        Blend_8133d8(
            _mm_unpacklo_pi8(_mm_cvtsi32_si64(static_cast<int>(a)), zero),
            _mm_unpacklo_pi8(_mm_cvtsi32_si64(static_cast<int>(b)), zero),
            left, right, round, zero));
}

}  // namespace nfs::video

NFS_BIND_CODE(0x008139d9, nfs::video::FillMiddleRow_8139d9);
NFS_DIAGNOSTIC_CODE(0x008139d9, nfs::video::FillMiddleRow_8139d9);
NFS_BIND_CODE(0x00813a4e, nfs::video::DoubleRow_813a4e);
NFS_DIAGNOSTIC_CODE(0x00813a4e, nfs::video::DoubleRow_813a4e);
NFS_BIND_CODE(0x008133d8, nfs::video::ScaleRow_8133d8);
NFS_DIAGNOSTIC_CODE(0x008133d8, nfs::video::ScaleRow_8133d8);
NFS_BIND_CODE(0x0081330e, nfs::video::ScaleRow_81330e);
NFS_DIAGNOSTIC_CODE(0x0081330e, nfs::video::ScaleRow_81330e);
