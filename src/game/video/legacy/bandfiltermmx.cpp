#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// The MMX twin of the deblocking band filter 0x00803370
// (video/bandfilter.cpp). 0x00801939 (video/decoderroutines.cpp) stores it at
// 0x009C6AD0 for both upper processor families; the plane filter reaches it
// through that word, cdecl with the same seven stack words as the plain C
// body. The body realigns its frame (`and esp,-16`) and reads its arguments
// through ebx; the aligned locals are ordinary locals here. It uses mm0..mm7
// and never executes `emms`: the MMX state is left for the caller, as in the
// original.
//
// Constants from the image: 0x0090B230 four words 4, 0x0090B240 four words
// 1, 0x0090B250 eight bytes 0x80 (the bias that turns `pcmpgtb` into an
// unsigned compare).

namespace nfs::video {
namespace {

// An eight-byte load or store at any address (`movq` has no alignment).
typedef __m64 Unaligned64_80b6be __attribute__((aligned(1), may_alias));

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

__attribute__((target("mmx"))) inline __m64 Load64_80b6be(const void* at) {
    return *static_cast<const Unaligned64_80b6be*>(at);
}

__attribute__((target("mmx"))) inline void Store64_80b6be(void* at,
                                                          __m64 value) {
    *static_cast<Unaligned64_80b6be*>(at) = value;
}

__attribute__((target("mmx"))) inline __m64 Constant64_80b6be(
    unsigned address) {
    return Load64_80b6be(reinterpret_cast<const void*>(address));
}

// Ten lines of eight pixels widened to words: line k, pixel i at [k][i]
// (the 0xA0-byte buffer at [ebp-0x160]).
typedef unsigned short Lines_80b6be[10][8];

// Eight filtered lines, low four pixels at [k][0], high four at [k][1]
// (the 0x80-byte buffer at [ebp-0x1E0]).
typedef __m64 Filtered_80b6be[8][2];

__attribute__((target("mmx"))) inline __m64 Half_80b6be(
    const Lines_80b6be& lines, int line, int half) {
    return Load64_80b6be(&lines[line][half * 4]);
}

// The two thresholds as bytes: q with unsigned saturation, and the flatness
// limit 3q >> 2 (wrapping `paddw`, arithmetic `psraw`) less the 0x80 bias
// (0x0080B764..0x0080B7B7, again at 0x0080BE62..0x0080BE90).
struct Spread_80b6be {
    __m64 quantiser;
    __m64 limit;
};

__attribute__((target("mmx"))) inline Spread_80b6be MakeSpread_80b6be(int q) {
    __m64 words = _mm_cvtsi32_si64(q);
    words = _mm_unpacklo_pi16(words, words);
    words = _mm_unpacklo_pi32(words, words);
    __m64 triple = _mm_add_pi16(words, words);
    triple = _mm_add_pi16(triple, words);
    Spread_80b6be spread;
    spread.quantiser = _mm_packs_pu16(words, words);
    triple = _mm_srai_pi16(triple, 2);
    triple = _mm_packs_pu16(triple, triple);
    spread.limit = _mm_sub_pi8(triple, Constant64_80b6be(NFS_AT(data_0090B250)));
    return spread;
}

// |a - b| per byte: `psubusb` both ways, `por`.
__attribute__((target("mmx"))) inline __m64 Distance_80b6be(__m64 a,
                                                            __m64 b) {
    return _mm_or_si64(_mm_subs_pu8(a, b), _mm_subs_pu8(b, a));
}

// Lanes where value < bound, both unsigned: `psubb` 0x80 from the value,
// `pcmpgtb` against the bound that already carries the bias.
__attribute__((target("mmx"))) inline __m64 Below_80b6be(__m64 biased_bound,
                                                         __m64 value) {
    return _mm_cmpgt_pi8(biased_bound,
                         _mm_sub_pi8(value, Constant64_80b6be(NFS_AT(data_0090B250))));
}

// One output line of the flat case: ((acc + addend) >> 3 - base) & mask,
// plus base; base is the line itself or its corrected value.
__attribute__((target("mmx"))) inline __m64 Blend_80b6be(__m64 acc,
                                                         __m64 addend,
                                                         __m64 base,
                                                         __m64 mask) {
    __m64 value = _mm_add_pi16(addend, acc);
    value = _mm_srai_pi16(value, 3);
    value = _mm_sub_pi16(value, base);
    value = _mm_and_si64(value, mask);
    return _mm_add_pi16(value, base);
}

// Four pixels across the edge (0x0080B97B..0x0080BB4A for the low half; the
// same for the high half at 0x0080BB54 and for the vertical pass at
// 0x0080C0DA and 0x0080C2B3). Line 4 and line 5 are the two sides.
//
// Correction (0x0080B98F..0x0080B9FD): f = (r3 - r6 + 4 + 3(r5 - r4)) >> 3;
// step = sign(f) * (L -us |L - |f||), both absolutes by `pxor`/`psubsw`;
// r4 + step and r5 - step are clamped to bytes (`packuswb`) and widened
// back.
//
// Smoothing (0x0080BA04..0x0080BB4A): acc = 3 r0 + r1 + r2 + r3 + r4 + 4,
// sliding by one line out and one in; line k takes (acc + r_k) >> 3 where
// the mask is set and keeps its own value (corrected for 4 and 5) where not.
__attribute__((target("mmx"))) inline void FilterHalf_80b6be(
    const Lines_80b6be& lines, int half, __m64 mask, __m64 correction,
    Filtered_80b6be& out) {
    const __m64 four = Constant64_80b6be(NFS_AT(data_0090B230));
    const __m64 r0 = Half_80b6be(lines, 0, half);
    const __m64 r1 = Half_80b6be(lines, 1, half);
    const __m64 r2 = Half_80b6be(lines, 2, half);
    const __m64 r3 = Half_80b6be(lines, 3, half);
    const __m64 r4 = Half_80b6be(lines, 4, half);
    const __m64 r5 = Half_80b6be(lines, 5, half);
    const __m64 r6 = Half_80b6be(lines, 6, half);
    const __m64 r7 = Half_80b6be(lines, 7, half);
    const __m64 r8 = Half_80b6be(lines, 8, half);
    const __m64 r9 = Half_80b6be(lines, 9, half);

    __m64 across = _mm_sub_pi16(r5, r4);
    __m64 filter = _mm_sub_pi16(r3, r6);
    const __m64 twice = _mm_add_pi16(across, across);
    filter = _mm_add_pi16(filter, four);
    across = _mm_add_pi16(across, twice);
    filter = _mm_add_pi16(filter, across);
    filter = _mm_srai_pi16(filter, 3);
    __m64 sign = _mm_srai_pi16(filter, 15);
    const __m64 size = _mm_subs_pi16(_mm_xor_si64(filter, sign), sign);
    sign = _mm_or_si64(sign, Constant64_80b6be(NFS_AT(data_0090B240)));
    __m64 room = _mm_sub_pi16(correction, size);
    const __m64 room_sign = _mm_srai_pi16(room, 15);
    room = _mm_subs_pi16(_mm_xor_si64(room, room_sign), room_sign);
    __m64 step = _mm_subs_pu16(correction, room);
    step = _mm_mullo_pi16(step, sign);
    __m64 near = _mm_add_pi16(r4, step);
    __m64 far = _mm_sub_pi16(r5, step);
    const __m64 zero = _mm_setzero_si64();
    near = _mm_packs_pu16(near, near);
    far = _mm_packs_pu16(far, far);
    near = _mm_unpacklo_pi8(near, zero);
    far = _mm_unpacklo_pi8(far, zero);

    __m64 acc = _mm_add_pi16(r0, r0);
    acc = _mm_add_pi16(acc, r0);
    acc = _mm_add_pi16(acc, r2);
    __m64 inner = _mm_add_pi16(r1, r3);
    acc = _mm_add_pi16(acc, r4);
    inner = _mm_add_pi16(inner, four);
    acc = _mm_add_pi16(acc, inner);
    out[0][half] = Blend_80b6be(acc, r1, r1, mask);
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r0), r5);
    out[1][half] = Blend_80b6be(acc, r2, r2, mask);
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r0), r6);
    out[2][half] = Blend_80b6be(acc, r3, r3, mask);
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r0), r7);
    out[3][half] = Blend_80b6be(acc, r4, near, mask);
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r1), r8);
    out[4][half] = Blend_80b6be(acc, r5, far, mask);
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r2), r9);
    out[5][half] = Blend_80b6be(acc, r6, r6, mask);
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r3), r9);
    out[6][half] = Blend_80b6be(acc, r7, r7, mask);
    acc = _mm_add_pi16(_mm_sub_pi16(acc, r4), r9);
    out[7][half] = Blend_80b6be(acc, r8, r8, mask);
}

// The eight activity bytes summed in the original's order
// (0x0080BDB0..0x0080BDE6: bytes 6 and 7 first, then 5 down to 0).
inline int SumBytes_80b6be(const unsigned char* bytes) {
    int sum = bytes[6] + bytes[7];
    sum += bytes[5];
    sum += bytes[4];
    sum += bytes[3];
    sum += bytes[2];
    sum += bytes[1];
    sum += bytes[0];
    return sum;
}

// The horizontal edge between the band above and this block
// (0x0080B764..0x0080BD9C): ten lines in-5*stride .. in+4*stride are read,
// the eight inner ones written to out-4*stride .. out+3*stride. The two
// activities go to `left` and `right`, eight bytes each.
__attribute__((target("mmx"), always_inline)) inline void FilterAcross_80b6be(
    const unsigned char* in, unsigned char* out, int stride, int q,
    __m64 correction, unsigned char* left, unsigned char* right) {
    alignas(8) Lines_80b6be lines;
    Filtered_80b6be filtered;
    const Spread_80b6be spread = MakeSpread_80b6be(q);
    const __m64 zero = _mm_setzero_si64();
    __m64 rows[10];
    for (int k = 0; k < 10; ++k) {
        rows[k] = Load64_80b6be(in + (k - 5) * stride);
        Store64_80b6be(&lines[k][0], _mm_unpacklo_pi8(rows[k], zero));
        Store64_80b6be(&lines[k][4], _mm_unpackhi_pi8(rows[k], zero));
    }

    // 0x0080B7D5..0x0080B866, sequential saturating sum.
    __m64 activity = Distance_80b6be(rows[0], rows[1]);
    activity = _mm_adds_pu8(activity, Distance_80b6be(rows[1], rows[2]));
    activity = _mm_adds_pu8(activity, Distance_80b6be(rows[2], rows[3]));
    activity = _mm_adds_pu8(activity, Distance_80b6be(rows[3], rows[4]));
    Store64_80b6be(left, activity);
    __m64 mask = Below_80b6be(spread.limit, activity);
    const __m64 quantiser =
        _mm_sub_pi8(spread.quantiser, Constant64_80b6be(NFS_AT(data_0090B250)));
    mask = _mm_and_si64(
        mask, Below_80b6be(quantiser, Distance_80b6be(rows[5], rows[4])));

    // 0x0080B8B0..0x0080B950.
    activity = Distance_80b6be(rows[6], rows[5]);
    activity = _mm_adds_pu8(activity, Distance_80b6be(rows[7], rows[6]));
    activity = _mm_adds_pu8(activity, Distance_80b6be(rows[8], rows[7]));
    activity = _mm_adds_pu8(activity, Distance_80b6be(rows[9], rows[8]));
    Store64_80b6be(right, activity);
    mask = _mm_and_si64(Below_80b6be(spread.limit, activity), mask);

    FilterHalf_80b6be(lines, 0, _mm_unpacklo_pi8(mask, mask), correction,
                      filtered);
    FilterHalf_80b6be(lines, 1, _mm_unpackhi_pi8(mask, mask), correction,
                      filtered);

    // 0x0080BD2D..0x0080BD9C.
    for (int k = 0; k < 8; ++k) {
        Store64_80b6be(out + (k - 4) * stride,
                       _mm_packs_pu16(filtered[k][0], filtered[k][1]));
    }
}

// Four lines of eight bytes turned into eight columns of four words, placed
// in lines[1..8] at pixel 4 * half (0x0080BEB0..0x0080BF21, and
// 0x0080BF25..0x0080BFA6 for the second four).
__attribute__((target("mmx"))) inline void TransposeIn_80b6be(
    const unsigned char* at, int stride, int half, __m64 zero,
    Lines_80b6be& lines) {
    const __m64 l0 = Load64_80b6be(at);
    const __m64 l1 = Load64_80b6be(at + stride);
    const __m64 l2 = Load64_80b6be(at + 2 * stride);
    const __m64 l3 = Load64_80b6be(at + 3 * stride);
    const __m64 low01 = _mm_unpacklo_pi8(l0, l1);
    const __m64 high01 = _mm_unpackhi_pi8(l0, l1);
    const __m64 low23 = _mm_unpacklo_pi8(l2, l3);
    const __m64 high23 = _mm_unpackhi_pi8(l2, l3);
    const __m64 columns01 = _mm_unpacklo_pi16(low01, low23);
    const __m64 columns23 = _mm_unpackhi_pi16(low01, low23);
    const __m64 columns45 = _mm_unpacklo_pi16(high01, high23);
    const __m64 columns67 = _mm_unpackhi_pi16(high01, high23);
    const int at_pixel = half * 4;
    Store64_80b6be(&lines[1][at_pixel], _mm_unpacklo_pi8(columns01, zero));
    Store64_80b6be(&lines[2][at_pixel], _mm_unpackhi_pi8(columns01, zero));
    Store64_80b6be(&lines[3][at_pixel], _mm_unpacklo_pi8(columns23, zero));
    Store64_80b6be(&lines[4][at_pixel], _mm_unpackhi_pi8(columns23, zero));
    Store64_80b6be(&lines[5][at_pixel], _mm_unpacklo_pi8(columns45, zero));
    Store64_80b6be(&lines[6][at_pixel], _mm_unpackhi_pi8(columns45, zero));
    Store64_80b6be(&lines[7][at_pixel], _mm_unpacklo_pi8(columns67, zero));
    Store64_80b6be(&lines[8][at_pixel], _mm_unpackhi_pi8(columns67, zero));
}

// Four columns of eight words back into four lines of eight bytes
// (0x0080C492..0x0080C521, and 0x0080C52B..0x0080C5BA for the second four).
__attribute__((target("mmx"))) inline void TransposeOut_80b6be(
    const Filtered_80b6be& filtered, int half, unsigned char* at,
    int stride) {
    const __m64 a12 = _mm_unpacklo_pi16(filtered[0][half], filtered[1][half]);
    const __m64 b12 = _mm_unpackhi_pi16(filtered[0][half], filtered[1][half]);
    const __m64 a34 = _mm_unpacklo_pi16(filtered[2][half], filtered[3][half]);
    const __m64 b34 = _mm_unpackhi_pi16(filtered[2][half], filtered[3][half]);
    const __m64 a56 = _mm_unpacklo_pi16(filtered[4][half], filtered[5][half]);
    const __m64 b56 = _mm_unpackhi_pi16(filtered[4][half], filtered[5][half]);
    const __m64 a78 = _mm_unpacklo_pi16(filtered[6][half], filtered[7][half]);
    const __m64 b78 = _mm_unpackhi_pi16(filtered[6][half], filtered[7][half]);
    Store64_80b6be(at, _mm_packs_pu16(_mm_unpacklo_pi32(a12, a34),
                                      _mm_unpacklo_pi32(a56, a78)));
    Store64_80b6be(at + stride,
                   _mm_packs_pu16(_mm_unpackhi_pi32(a12, a34),
                                  _mm_unpackhi_pi32(a56, a78)));
    Store64_80b6be(at + 2 * stride,
                   _mm_packs_pu16(_mm_unpacklo_pi32(b12, b34),
                                  _mm_unpacklo_pi32(b56, b78)));
    Store64_80b6be(at + 3 * stride,
                   _mm_packs_pu16(_mm_unpackhi_pi32(b12, b34),
                                  _mm_unpackhi_pi32(b56, b78)));
}

// The vertical edge on the left of this block, in the band above, filtered
// in place over eight lines (0x0080BE30..0x0080C5BA). `edge` is the first
// pixel right of the edge on the first line.
__attribute__((target("mmx"), always_inline)) inline void FilterDown_80b6be(
    unsigned char* edge, int stride, int q, __m64 correction,
    unsigned char* left, unsigned char* right) {
    alignas(8) Lines_80b6be lines;
    Filtered_80b6be filtered;

    // 0x0080BE3E..0x0080BE5E: the two outer pixels, one line at a time.
    const unsigned char* outer = edge + 4;
    for (unsigned line = 0; line < 8; ++line) {
        lines[0][line] = outer[-9];
        lines[9][line] = outer[0];
        outer += stride;
    }

    const Spread_80b6be spread = MakeSpread_80b6be(q);
    unsigned char* const at = edge - 4;
    const __m64 zero = _mm_setzero_si64();
    TransposeIn_80b6be(at, stride, 0, zero, lines);
    TransposeIn_80b6be(at + 4 * stride, stride, 1, zero, lines);

    // 0x0080BFAD..0x0080C0CB: the same three tests on the lines packed back
    // to bytes, the saturating sums taken in pairs.
    __m64 packed[10];
    for (int k = 0; k < 10; ++k) {
        packed[k] = _mm_packs_pu16(Half_80b6be(lines, k, 0),
                                   Half_80b6be(lines, k, 1));
    }
    __m64 activity = _mm_adds_pu8(
        _mm_adds_pu8(Distance_80b6be(packed[0], packed[1]),
                     Distance_80b6be(packed[1], packed[2])),
        _mm_adds_pu8(Distance_80b6be(packed[2], packed[3]),
                     Distance_80b6be(packed[3], packed[4])));
    Store64_80b6be(left, activity);
    __m64 mask = Below_80b6be(spread.limit, activity);
    const __m64 quantiser =
        _mm_sub_pi8(spread.quantiser, Constant64_80b6be(NFS_AT(data_0090B250)));
    mask = _mm_and_si64(
        mask, Below_80b6be(quantiser, Distance_80b6be(packed[5], packed[4])));
    activity = _mm_adds_pu8(
        _mm_adds_pu8(Distance_80b6be(packed[5], packed[6]),
                     Distance_80b6be(packed[6], packed[7])),
        _mm_adds_pu8(Distance_80b6be(packed[7], packed[8]),
                     Distance_80b6be(packed[8], packed[9])));
    Store64_80b6be(right, activity);
    mask = _mm_and_si64(Below_80b6be(spread.limit, activity), mask);

    FilterHalf_80b6be(lines, 0, _mm_unpacklo_pi8(mask, mask), correction,
                      filtered);
    FilterHalf_80b6be(lines, 1, _mm_unpackhi_pi8(mask, mask), correction,
                      filtered);

    TransposeOut_80b6be(filtered, 0, at, stride);
    TransposeOut_80b6be(filtered, 1, at + 4 * stride, stride);
}

// Four words of the correction limit: the low word of the entry of the
// table 0x009C67EC points to (0x0080B700..0x0080B715, `movq [ebp-0x70]`).
__attribute__((target("mmx"))) inline __m64 Correction_80b6be(int entry) {
    alignas(8) short words[4];
    words[0] = static_cast<short>(entry);
    words[1] = static_cast<short>(entry);
    words[2] = static_cast<short>(entry);
    words[3] = static_cast<short>(entry);
    return Load64_80b6be(words);
}

}  // namespace

// 0x0080B6BE, 4006 bytes. The MMX twin of FilterBand_803370: the same band,
// eight columns at a time. q = thresholds[[context+0x0C]]; the correction
// limit is the entry [context+0x0C] of the table 0x009C67EC points to. For
// each block from `first` while below first + count (unsigned `jb` at
// 0x0080C655): the horizontal edge with the band above, from `source` into
// `target`, activity to sums[block] and sums[block + count]; then, for every
// block but the first (`jne` at 0x0080BE25), the vertical edge on its left
// in the band above, in place in `target` eight lines up, activity to
// sums[block - 1] and sums[block]. sums is [context+0x28], reread for every
// add. Cdecl, seven stack words, bare `ret`, no `emms`.
__attribute__((target("mmx"))) void FilterBandMmx_80b6be(
    void* context, const unsigned char* source, unsigned char* target,
    int stride, unsigned count, unsigned first, const int* thresholds) {
    const unsigned level = At<unsigned>(context, 0xc);
    // [ebp-0x54]: both passes of every block read q back from it and spread
    // it afresh; the slot keeps the two spreads from being merged.
    volatile int q = thresholds[level];
    const int entry =
        (*reinterpret_cast<const int* const*>(NFS_AT(bss_009C67EC)))[level];
    const unsigned end = count + first;
    if (first >= end) {
        return;
    }
    const __m64 correction = Correction_80b6be(entry);
    alignas(8) unsigned char left[8];
    alignas(8) unsigned char right[8];
    const unsigned char* in = source;
    unsigned char* out = target;
    unsigned char* above = target - stride * 8;
    unsigned high = end;
    unsigned block = first;
    do {
        FilterAcross_80b6be(in, out, stride, q, correction, left, right);
        At<int*>(context, 0x28)[block] += SumBytes_80b6be(left);
        At<int*>(context, 0x28)[high] += SumBytes_80b6be(right);
        if (block != first) {
            FilterDown_80b6be(above, stride, q, correction, left, right);
            At<int*>(context, 0x28)[block - 1u] += SumBytes_80b6be(left);
            At<int*>(context, 0x28)[block] += SumBytes_80b6be(right);
        }
        ++block;
        ++high;
        in += 8;
        out += 8;
        above += 8;
    } while (block < end);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0080b6be, nfs::video::FilterBandMmx_80b6be);
NFS_DIAGNOSTIC_CODE(0x0080b6be, nfs::video::FilterBandMmx_80b6be);
