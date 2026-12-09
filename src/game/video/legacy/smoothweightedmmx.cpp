#include <mmintrin.h>

#include "core/hook.h"
#include "core/original_data/location.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_filter_coefficient_catalog.h"

// The MMX twins of the weighted block smoothing of the movie decoder
// (video/smoothweighted.cpp, 0x00804CFE and 0x008052E5). 0x00801A40
// (video/decoderroutines.cpp) stores them at 0x009C6ADC and 0x009C6ABC
// when the processor has MMX; video/postfilterinter.cpp and
// video/postfilterprog.cpp call them through those words, cdecl with six
// stack words. None of them executes `emms`: the MMX state is left for the
// caller, as in the original.

namespace nfs::video {
namespace {

// An eight-byte load or store at any address (`movq` has no alignment).
typedef __m64 Unaligned64 __attribute__((aligned(1), may_alias));

__attribute__((target("mmx"))) inline __m64 Load64(const void* at) {
    return *static_cast<const Unaligned64*>(at);
}

__attribute__((target("mmx"))) inline __m64 Constant64(unsigned address) {
    return *reinterpret_cast<const __m64*>(address);
}

// Eight bytes of `value` spread to all lanes: `movd` then `punpcklbw r,r`
// three times.
__attribute__((target("mmx"))) inline __m64 Spread64(int value) {
    __m64 lanes = _mm_cvtsi32_si64(value);
    lanes = _mm_unpacklo_pi8(lanes, lanes);
    lanes = _mm_unpacklo_pi8(lanes, lanes);
    return _mm_unpacklo_pi8(lanes, lanes);
}

// Signed bytes widened to words: `punpcklbw`/`punpckhbw` into the high
// byte of a zero register, then `psraw 8`.
__attribute__((target("mmx"))) inline void Widen64(__m64 bytes, __m64* out) {
    out[0] = _mm_srai_pi16(_mm_unpacklo_pi8(_mm_setzero_si64(), bytes), 8);
    out[1] = _mm_srai_pi16(_mm_unpackhi_pi8(_mm_setzero_si64(), bytes), 8);
}

}  // namespace

namespace {

// One edge of 0x0080F6E2 (the block 0x0080F79E..0x0080F7F4, repeated for
// the left and right neighbours and the ninth row): d = |here - there| per
// byte (`psubusb` both ways, `por`). The weight is base - d saturated at 0
// (`psubusb`), pushed through `paddsb`/`psubsb` with `cap`; where d is above
// base + 0x40 (both xor 0x80, then `pcmpgtb`: an unsigned compare) the lane
// is or-ed with `floor`. The eight weights are stored widened to words.
// With `Doubled` (0x00810107) d is doubled first, `paddusb d,d` (unsigned
// saturation) right after the `por`.
template <bool Doubled>
__attribute__((target("mmx"))) inline void EdgeWeights_80f6e2(
    const unsigned char* here, const unsigned char* there, __m64 base,
    __m64 cap, __m64 floor, __m64* out) {
    __m64 distance = Load64(here);
    __m64 other = Load64(there);
    const __m64 copy = distance;
    distance = _mm_subs_pu8(distance, other);
    other = _mm_subs_pu8(other, copy);
    distance = _mm_or_si64(distance, other);
    if (Doubled) {
        distance = _mm_adds_pu8(distance, distance);
    }
    __m64 weight = _mm_subs_pu8(base, distance);
    const __m64 flip = Constant64(NFS_AT(data_0090B2D0));
    __m64 edge = _mm_add_pi8(base, Constant64(NFS_AT(data_0090B2A0)));
    edge = _mm_xor_si64(edge, flip);
    distance = _mm_xor_si64(distance, flip);
    __m64 far = _mm_cmpgt_pi8(distance, edge);
    far = _mm_and_si64(far, floor);
    weight = _mm_adds_pi8(weight, cap);
    weight = _mm_subs_pi8(weight, cap);
    weight = _mm_or_si64(weight, far);
    Widen64(weight, out);
}

// One output row of 0x0080F6E2 (0x0080F929..0x0080FA17, unrolled eight
// times): the four neighbours times their word weights plus the pixel times
// 0x80 minus the four weights (`pmullw`, wrapping `paddw`), + 0x40 and
// + 0x4000, less 0x4000 with unsigned saturation (`psubusw`: the negative
// sums go to zero), `psrlw 7`, packed with unsigned saturation. Low four
// pixels in one register, high four in the other.
__attribute__((target("mmx"))) inline void BlendRow_80f6e2(
    const unsigned char* line, unsigned char* target, int stride,
    const __m64* up, const __m64* down, const __m64* left,
    const __m64* right) {
    const __m64 zero = _mm_setzero_si64();
    __m64 weightLow = up[0];
    __m64 weightHigh = up[1];
    __m64 bytes = Load64(line - stride);
    __m64 low = _mm_mullo_pi16(_mm_unpacklo_pi8(bytes, zero), weightLow);
    __m64 high = _mm_mullo_pi16(_mm_unpackhi_pi8(bytes, zero), weightHigh);
    bytes = Load64(line + stride);
    weightLow = _mm_add_pi16(weightLow, down[0]);
    low = _mm_add_pi16(low,
                       _mm_mullo_pi16(_mm_unpacklo_pi8(bytes, zero),
                                      down[0]));
    weightHigh = _mm_add_pi16(weightHigh, down[1]);
    high = _mm_add_pi16(high,
                        _mm_mullo_pi16(_mm_unpackhi_pi8(bytes, zero),
                                       down[1]));
    bytes = Load64(line - 1);
    weightLow = _mm_add_pi16(weightLow, left[0]);
    low = _mm_add_pi16(low,
                       _mm_mullo_pi16(_mm_unpacklo_pi8(bytes, zero),
                                      left[0]));
    weightHigh = _mm_add_pi16(weightHigh, left[1]);
    high = _mm_add_pi16(high,
                        _mm_mullo_pi16(_mm_unpackhi_pi8(bytes, zero),
                                       left[1]));
    bytes = Load64(line + 1);
    weightLow = _mm_add_pi16(weightLow, right[0]);
    low = _mm_add_pi16(low,
                       _mm_mullo_pi16(_mm_unpacklo_pi8(bytes, zero),
                                      right[0]));
    weightHigh = _mm_add_pi16(weightHigh, right[1]);
    high = _mm_add_pi16(high,
                        _mm_mullo_pi16(_mm_unpackhi_pi8(bytes, zero),
                                       right[1]));
    bytes = Load64(line);
    const __m64 whole = Constant64(NFS_AT(data_0090B280));
    low = _mm_add_pi16(
        low, _mm_mullo_pi16(_mm_unpacklo_pi8(bytes, zero),
                            _mm_sub_pi16(whole, weightLow)));
    high = _mm_add_pi16(
        high, _mm_mullo_pi16(_mm_unpackhi_pi8(bytes, zero),
                             _mm_sub_pi16(Constant64(NFS_AT(data_0090B280)),
                                          weightHigh)));
    const __m64 half = Constant64(NFS_AT(data_0090B290));
    const __m64 bias = _mm_slli_pi16(half, 8);
    low = _mm_add_pi16(_mm_add_pi16(low, half), bias);
    high = _mm_add_pi16(_mm_add_pi16(high, half), bias);
    low = _mm_srli_pi16(_mm_subs_pu16(low, bias), 7);
    high = _mm_srli_pi16(_mm_subs_pu16(high, bias), 7);
    *static_cast<Unaligned64*>(static_cast<void*>(target)) =
        _mm_packs_pu16(low, high);
}

}  // namespace

// 0x0080F6E2, 2597 bytes. MMX weighted four-neighbour smoothing of an 8x8
// block, the twin of 0x00804CFE. Template: `CapTable` 0x0090B2E0 and no
// doubling for 0x0080F6E2; see 0x00810107 below for the other instance.
// strength is the low byte of
// strengths[quantiser], floor the low byte of 0x0090ACB8[quantiser], both
// spread to eight lanes (0x0080F753..0x0080F776). base = strength + 0x20
// (`paddb` 0x0090B2B0); cap = 0x7F & ~min(3 * strength, 0x20), the triple
// wrapping (`paddb` twice) and the minimum by `paddusb`/`psubusb` of 0xDF
// (0x0090B2E0), the mask 0x0090B2C0 by `pandn`. The weights: row r against
// row r - 1 for r = 0..8 (frame -0xB0, nine entries, the ninth after the
// loop at 0x0080F8C3), pixel x against x - 1 (-0x1B0) and x + 1 (-0x130)
// for the eight rows; the row loop runs until the row pointer equals
// source + 8 * stride (`cmp; jne` at 0x0080F8BD, first pass
// unconditional). Then the eight rows (0x0080F91D..0x008100F4), each
// stored before the next is read. The pushes of ecx/edx/eax/ebx around the
// block only save and restore them. The first word is not read. cdecl, six
// stack words, bare `ret`.
template <auto CapTable, bool Doubled>
__attribute__((target("mmx"))) void SmoothBlock_80f6e2(
    void* unused, const unsigned char* source, unsigned char* target,
    int stride, int quantiser, const int* strengths) {
    (void)unused;
    const int strength = static_cast<const volatile int*>(strengths)[quantiser];
    const int floorWord = FilterCoefficientCatalog().ReadSmoothingFloor(quantiser);
    __m64 base = Spread64(strength);
    const __m64 floor = Spread64(floorWord);
    __m64 cap = _mm_add_pi8(_mm_add_pi8(base, base), base);
    cap = _mm_adds_pu8(cap, Constant64(CapTable.Address()));
    base = _mm_add_pi8(base, Constant64(NFS_AT(data_0090B2B0)));
    cap = _mm_subs_pu8(cap, Constant64(CapTable.Address()));
    cap = _mm_andnot_si64(cap, Constant64(NFS_AT(data_0090B2C0)));

    alignas(16) __m64 vertical[9][2];
    alignas(16) __m64 horizontal[2][8][2];
    const unsigned char* line = source;
    const unsigned char* const end = source + stride * 8;
    __m64* up = vertical[0];
    __m64* side = horizontal[0][0];
    do {
        EdgeWeights_80f6e2<Doubled>(line, line - stride, base, cap, floor, up);
        EdgeWeights_80f6e2<Doubled>(line, line - 1, base, cap, floor, side);
        EdgeWeights_80f6e2<Doubled>(line, line + 1, base, cap, floor,
                                    side + 16);
        line += stride;
        up += 2;
        side += 2;
    } while (line != end);
    EdgeWeights_80f6e2<Doubled>(line, line - stride, base, cap, floor, up);

    line = source;
    for (int r = 0; r < 8; ++r) {
        BlendRow_80f6e2(line, target, stride, vertical[r], vertical[r + 1],
                        horizontal[0][r], horizontal[1][r]);
        line += stride;
        target += stride;
    }
}

// 0x00810107, 2609 bytes. The twin of 0x0080F6E2 for 0x008052E5, stored
// at 0x009C6ABC: instruction for instruction the same body (compared after
// masking the jump targets) except that the cap uses 0xE7 (0x0090B2F0 at
// 0x008101A4/0x008101B2), so min(3 * strength, 0x18), and that each
// distance is doubled with unsigned saturation (`paddusb mm3,mm3` at
// 0x008101D9, 0x00810236, 0x00810293 and, for the ninth row, 0x00810307).
// cdecl, six stack words, bare `ret`.
template void SmoothBlock_80f6e2<NFS_COPY_LOCATION(data_0090B2E0), false>(
    void*, const unsigned char*, unsigned char*, int, int, const int*);
template void SmoothBlock_80f6e2<NFS_COPY_LOCATION(data_0090B2F0), true>(
    void*, const unsigned char*, unsigned char*, int, int, const int*);

}  // namespace nfs::video

NFS_BIND_CODE(0x0080f6e2, nfs::video::SmoothBlock_80f6e2<NFS_COPY_LOCATION(data_0090B2E0), false>);
NFS_DIAGNOSTIC_CODE(0x0080f6e2, nfs::video::SmoothBlock_80f6e2<NFS_COPY_LOCATION(data_0090B2E0), false>);
NFS_BIND_CODE(0x00810107, nfs::video::SmoothBlock_80f6e2<NFS_COPY_LOCATION(data_0090B2F0), true>);
NFS_DIAGNOSTIC_CODE(0x00810107, nfs::video::SmoothBlock_80f6e2<NFS_COPY_LOCATION(data_0090B2F0), true>);
