#include <emmintrin.h>
#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"
#include "game/video/vp6/vp6_filter_coefficient_catalog.h"

// The SSE2 twin of the doubled-distance weighted block smoothing of the
// movie decoder (plain 0x008052E5, MMX twin 0x00810107 in
// video/smoothweightedmmx.cpp). It differs from 0x00813F59
// (video/smoothweightedsse.cpp) only by the cap table (0x0090B410, 0xE7,
// instead of 0x0090B400, 0xDF) and by doubling each distance with
// `paddusb r,r` (0x0081432D, 0x00814380, 0x008143D7, 0x00814443). The
// decoder setup (video/decoderroutines.cpp) stores it at 0x009C6ABC when the
// probe reports SSE2; video/postfilterinter.cpp calls it through that word,
// cdecl with six stack words. It never executes `emms`: the MMX state is
// left for the caller, as in the original.

namespace nfs::video {
namespace {

// An eight-byte load at any address (`movq mm,[p]`).
typedef __m64 Unaligned64_814256 __attribute__((aligned(1), may_alias));

__attribute__((target("mmx"))) inline __m64 Load64_814256(const void* at) {
    return *static_cast<const Unaligned64_814256*>(at);
}

__attribute__((target("mmx"))) inline __m64 Constant64_814256(
    const std::uint64_t& bytes) {
    return *reinterpret_cast<const __m64*>(&bytes);
}

__attribute__((target("sse2"))) inline __m128i Constant128_814256(
    const Vp6WordLanes& lanes) {
    return _mm_load_si128(reinterpret_cast<const __m128i*>(lanes.words));
}

// Eight bytes of `value` spread to all lanes: `movd` then `punpcklbw r,r`
// three times (0x008142C7..0x008142EB).
__attribute__((target("mmx"))) inline __m64 Spread64_814256(int value) {
    __m64 lanes = _mm_cvtsi32_si64(value);
    lanes = _mm_unpacklo_pi8(lanes, lanes);
    lanes = _mm_unpacklo_pi8(lanes, lanes);
    return _mm_unpacklo_pi8(lanes, lanes);
}

// One edge weight (0x00814313..0x00814373, repeated for the left and right
// neighbours and the ninth row): d = 2 * |here - there| per byte
// (`psubusb` both ways, `por`, then `paddusb d,d`: the doubling saturates
// at 0xFF); the weight is base - d saturated at 0 (`psubusb`), pushed
// through `paddsb`/`psubsb` with `cap`; where d is above base + 0x40
// (0x0090B3C0; both xor 0x80 from 0x0090B3F0, then `pcmpgtb`: an unsigned
// compare) the lane is or-ed with `floor`. The eight weights are widened to
// signed words (`movq2dq`, `punpcklbw` into the high byte of a zero
// register, `psraw 8`) and stored with `movdqa`.
__attribute__((target("mmx,sse2"))) inline void EdgeWeights_814256(
    const unsigned char* here, const unsigned char* there, __m64 base,
    __m64 cap, __m64 floor, __m128i* out) {
    __m64 distance = Load64_814256(here);
    __m64 other = Load64_814256(there);
    const __m64 copy = distance;
    distance = _mm_subs_pu8(distance, other);
    other = _mm_subs_pu8(other, copy);
    distance = _mm_or_si64(distance, other);
    distance = _mm_adds_pu8(distance, distance);
    __m64 weight = _mm_subs_pu8(base, distance);
    const __m64 flip = Constant64_814256(SimdFilterConstants().smoothingSignBias.bytes);
    __m64 edge = _mm_add_pi8(base, Constant64_814256(SimdFilterConstants().smoothingEdgeThreshold.bytes));
    edge = _mm_xor_si64(edge, flip);
    distance = _mm_xor_si64(distance, flip);
    __m64 far = _mm_cmpgt_pi8(distance, edge);
    far = _mm_and_si64(far, floor);
    weight = _mm_adds_pi8(weight, cap);
    weight = _mm_subs_pi8(weight, cap);
    weight = _mm_or_si64(weight, far);
    const __m128i wide = _mm_movpi64_epi64(weight);
    *out = _mm_srai_epi16(_mm_unpacklo_epi8(_mm_setzero_si128(), wide), 8);
}

// Eight source bytes widened to words (`movq xmm,[p]`, `punpcklbw` with a
// zero register).
__attribute__((target("sse2"))) inline __m128i Widen128_814256(
    const unsigned char* at) {
    return _mm_unpacklo_epi8(
        _mm_loadl_epi64(reinterpret_cast<const __m128i*>(at)),
        _mm_setzero_si128());
}

// One output row (0x00814491..0x00814543): the four neighbours times their
// word weights plus the pixel times 0x80 (0x0090B3A0) minus the four
// weights (`pmullw`, wrapping `paddw`), + 0x40 (0x0090B3B0) and + 0x4000
// (`psllw 8` of it), less 0x4000 with unsigned saturation (`psubusw`),
// `psrlw 7`, packed with unsigned saturation; the low eight bytes are
// stored (`movq`).
__attribute__((target("sse2"))) inline void BlendRow_814256(
    const unsigned char* line, unsigned char* target, int stride,
    const __m128i* up, const __m128i* down, const __m128i* left,
    const __m128i* right) {
    __m128i sum = _mm_mullo_epi16(Widen128_814256(line - stride), *up);
    __m128i weights = _mm_add_epi16(*up, *down);
    sum = _mm_add_epi16(sum,
                        _mm_mullo_epi16(Widen128_814256(line + stride),
                                        *down));
    weights = _mm_add_epi16(weights, *left);
    sum = _mm_add_epi16(sum,
                        _mm_mullo_epi16(Widen128_814256(line - 1), *left));
    weights = _mm_add_epi16(weights, *right);
    sum = _mm_add_epi16(sum,
                        _mm_mullo_epi16(Widen128_814256(line + 1), *right));
    const __m128i centre = _mm_sub_epi16(Constant128_814256(SimdFilterConstants().smoothingTotalWeight),
                                         weights);
    sum = _mm_add_epi16(sum, _mm_mullo_epi16(Widen128_814256(line), centre));
    const __m128i half = Constant128_814256(SimdFilterConstants().smoothingRounding);
    const __m128i bias = _mm_slli_epi16(half, 8);
    sum = _mm_add_epi16(_mm_add_epi16(sum, half), bias);
    sum = _mm_srli_epi16(_mm_subs_epu16(sum, bias), 7);
    _mm_storel_epi64(reinterpret_cast<__m128i*>(target),
                     _mm_packus_epi16(sum, bias));
}

}  // namespace

// 0x00814256, 777 bytes. SSE2 weighted four-neighbour smoothing of an 8x8
// block with doubled distances, the twin of 0x008052E5 and of the MMX
// 0x00810107. strength is the low byte of strengths[quantiser], floor the
// low byte of 0x0090ACB8[quantiser], both spread to eight lanes. base =
// strength + 0x20 (`paddb` 0x0090B3D0); cap = 0x7F (0x0090B3E0) &
// ~min(3 * strength, 0x18), the triple wrapping (`paddb` twice) and the
// minimum by `paddusb`/`psubusb` of 0xE7 (0x0090B410), the mask by `pandn`.
// The weights: row r against row r - 1 for r = 0..8 (frame -0xB0, nine
// entries, the ninth after the loop at 0x00814429), pixel x against x - 1
// (-0x1B0) and x + 1 (-0x130) for the eight rows; the row loop runs until
// the row pointer equals source + 8 * stride (`cmp; jne` at 0x0081441C,
// first pass unconditional). Then the eight rows (`dec ebp; jne` at
// 0x00814548), each stored before the next is read. The pushes of
// ecx/edx/eax/ebx/ebp around the block only save and restore them. The
// first word is not read. cdecl, six stack words, bare `ret`.
__attribute__((target("mmx,sse2"))) void SmoothBlock_814256(
    void* unused, const unsigned char* source, unsigned char* target,
    int stride, int quantiser, const int* strengths) {
    (void)unused;
    const int strength = static_cast<const volatile int*>(strengths)[quantiser];
    const int floorWord = FilterCoefficientCatalog().ReadSmoothingFloor(quantiser);
    __m64 base = Spread64_814256(strength);
    const __m64 floor = Spread64_814256(floorWord);
    __m64 cap = _mm_add_pi8(_mm_add_pi8(base, base), base);
    cap = _mm_adds_pu8(cap, Constant64_814256(SimdFilterConstants().smoothingMode5Cap));
    base = _mm_add_pi8(base, Constant64_814256(SimdFilterConstants().smoothingStrengthBias.bytes));
    cap = _mm_subs_pu8(cap, Constant64_814256(SimdFilterConstants().smoothingMode5Cap));
    cap = _mm_andnot_si64(cap, Constant64_814256(SimdFilterConstants().smoothingMaximumWeight.bytes));

    alignas(16) __m128i vertical[9];
    alignas(16) __m128i horizontal[2][8];
    const unsigned char* line = source;
    const unsigned char* const end = source + stride * 8;
    __m128i* up = vertical;
    __m128i* side = horizontal[0];
    do {
        EdgeWeights_814256(line, line - stride, base, cap, floor, up);
        EdgeWeights_814256(line, line - 1, base, cap, floor, side);
        EdgeWeights_814256(line, line + 1, base, cap, floor, side + 8);
        line += stride;
        ++up;
        ++side;
    } while (line != end);
    EdgeWeights_814256(line, line - stride, base, cap, floor, up);

    line = source;
    for (int r = 0; r < 8; ++r) {
        BlendRow_814256(line, target, stride, &vertical[r],
                        &vertical[r + 1], &horizontal[0][r],
                        &horizontal[1][r]);
        line += stride;
        target += stride;
    }
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00814256, nfs::video::SmoothBlock_814256);
NFS_DIAGNOSTIC_CODE(0x00814256, nfs::video::SmoothBlock_814256);
