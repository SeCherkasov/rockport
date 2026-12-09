#include <emmintrin.h>
#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"

// The MMX and SSE2 forms of the movie decoder's block reconstruction
// kernels. 0x0080673D (video/blockroutines.cpp) installs them into the
// single slots 0x009C6A64, 0x009C6A6C, 0x009C6820, 0x009C6814, 0x009C6824
// and 0x009C6A68; the plain forms of the same slots are
// video/upsamplecolumn.cpp (0x00816AC6, 0x00816B52, 0x00816BEE, 0x00816CD4) and
// video/filterrowedgeadaptive.cpp (0x007FD57A, 0x007FD67D). None of these
// kernels executes `emms`: the MMX state is left to the caller.

namespace nfs::video {

// 0x0081801F, 55 bytes. The block with no predictor (MMX form of
// 0x00816AC6): per row four and four words of `coefficients` packed to
// eight bytes with signed saturation (`packsswb`, the second four from
// memory), then xor-ed with the eight bytes 0x80 read from 0x0090B750
// before the loop (`por mm0,mm0` on it is an identity), stored at
// `destination`, which steps by `pitch`. Eight rows: the coefficient
// cursor steps by 16 until it reaches +0x80 (`cmp; jb`, unsigned, first
// turn unconditional). The first word is not read. cdecl, four words,
// bare `ret`.
__attribute__((target("mmx"))) void AddDcThenClamp_81801f(
    [[maybe_unused]] short* scratch, unsigned char* destination,
    const short* coefficients, int pitch) {
    const __m64 bias = *reinterpret_cast<const __m64*>(&SimdFilterConstants().reconstructionSignBias.bytes);
    const short* const end = coefficients + 0x40;
    do {
        __m64 packed =
            _mm_packs_pi16(*reinterpret_cast<const __m64*>(coefficients),
                           *reinterpret_cast<const __m64*>(coefficients + 4));
        packed = _mm_xor_si64(packed, bias);
        coefficients += 8;
        *reinterpret_cast<__m64*>(destination) = packed;
        destination += pitch;
    } while (coefficients < end);
}

// 0x00818056, 75 bytes. One byte predictor added to the coefficients (MMX
// form of 0x00816B52): per row eight predictor bytes widened with zero
// (`punpcklbw`/`punpckhbw`), each half added to four coefficient words
// with signed saturation (`paddsw`), packed back with unsigned saturation
// (`packuswb`) and stored; predictor and destination step by `pitch`,
// the coefficients by 16 until +0x80 (`cmp; jb`, unsigned). The first
// word is not read. cdecl, five words, bare `ret`.
__attribute__((target("mmx"))) void AddPredictorThenClamp_818056(
    [[maybe_unused]] short* scratch, unsigned char* destination,
    const unsigned char* predictor, const short* coefficients, int pitch) {
    const __m64 zero = _mm_setzero_si64();
    const short* const end = coefficients + 0x40;
    do {
        const __m64 pixels = *reinterpret_cast<const __m64*>(predictor);
        __m64 low = _mm_unpacklo_pi8(pixels, zero);
        low = _mm_adds_pi16(low,
                            *reinterpret_cast<const __m64*>(coefficients));
        __m64 high = _mm_unpackhi_pi8(pixels, zero);
        high = _mm_adds_pi16(
            high, *reinterpret_cast<const __m64*>(coefficients + 4));
        predictor += pitch;
        coefficients += 8;
        *reinterpret_cast<__m64*>(destination) = _mm_packs_pu16(low, high);
        destination += pitch;
    } while (coefficients < end);
}

// 0x008180A1, 110 bytes. Two byte predictors averaged plus the
// coefficients (MMX form of 0x00816BEE): per row both predictors widened
// with zero, added (`paddw`, wrapping), shifted right logically by one
// (`psrlw`), the coefficient words added (`paddw`, wrapping), packed with
// unsigned saturation (`packuswb`) and stored; both predictors and the
// destination step by `pitch`, the coefficients by 16 until +0x80 (`cmp;
// jb`, unsigned). The first word is not read. cdecl, six words, bare
// `ret`.
__attribute__((target("mmx"))) void AverageThenClamp_8180a1(
    [[maybe_unused]] short* scratch, unsigned char* destination,
    const unsigned char* first, const unsigned char* second,
    const short* coefficients, int pitch) {
    const __m64 zero = _mm_setzero_si64();
    const short* const end = coefficients + 0x40;
    do {
        const __m64 one = *reinterpret_cast<const __m64*>(first);
        const __m64 two = *reinterpret_cast<const __m64*>(second);
        __m64 low = _mm_unpacklo_pi8(one, zero);
        __m64 high = _mm_unpackhi_pi8(one, zero);
        low = _mm_add_pi16(low, _mm_unpacklo_pi8(two, zero));
        high = _mm_add_pi16(high, _mm_unpackhi_pi8(two, zero));
        low = _mm_srli_pi16(low, 0x1);
        high = _mm_srli_pi16(high, 0x1);
        low = _mm_add_pi16(low,
                           *reinterpret_cast<const __m64*>(coefficients));
        high = _mm_add_pi16(
            high, *reinterpret_cast<const __m64*>(coefficients + 4));
        coefficients += 8;
        first += pitch;
        second += pitch;
        *reinterpret_cast<__m64*>(destination) = _mm_packs_pu16(low, high);
        destination += pitch;
    } while (coefficients < end);
}

// 0x0081882A, 69 bytes. The SSE2 form of 0x00818056: eight predictor bytes
// (`movq`) widened with zero, the eight coefficient words loaded aligned
// (`movdqa`) and added with signed saturation (`paddsw`), packed against
// zero with unsigned saturation (`packuswb`) and the low eight bytes
// stored (`movq`). Same steps and loop. cdecl, five words, bare `ret`.
__attribute__((target("sse,sse2"))) void AddPredictorThenClamp_81882a(
    [[maybe_unused]] short* scratch, unsigned char* destination,
    const unsigned char* predictor, const short* coefficients, int pitch) {
    const __m128i zero = _mm_setzero_si128();
    const short* const end = coefficients + 0x40;
    do {
        __m128i pixels =
            _mm_loadl_epi64(reinterpret_cast<const __m128i*>(predictor));
        const __m128i words =
            _mm_load_si128(reinterpret_cast<const __m128i*>(coefficients));
        pixels = _mm_unpacklo_epi8(pixels, zero);
        predictor += pitch;
        pixels = _mm_adds_epi16(pixels, words);
        coefficients += 8;
        pixels = _mm_packus_epi16(pixels, zero);
        _mm_storel_epi64(reinterpret_cast<__m128i*>(destination), pixels);
        destination += pitch;
    } while (coefficients < end);
}

// 0x0081886F, 95 bytes. The SSE2 form of 0x008180A1: both predictors
// (`movq`) widened with zero, added (`paddw`), shifted right logically by
// one (`psrlw`), the aligned coefficient words (`movdqa`) added (`paddw`),
// packed against zero (`packuswb`) and eight bytes stored (`movq`). Same
// steps and loop. cdecl, six words, bare `ret`.
__attribute__((target("sse,sse2"))) void AverageThenClamp_81886f(
    [[maybe_unused]] short* scratch, unsigned char* destination,
    const unsigned char* first, const unsigned char* second,
    const short* coefficients, int pitch) {
    const __m128i zero = _mm_setzero_si128();
    const short* const end = coefficients + 0x40;
    do {
        __m128i one = _mm_loadl_epi64(reinterpret_cast<const __m128i*>(first));
        __m128i two =
            _mm_loadl_epi64(reinterpret_cast<const __m128i*>(second));
        one = _mm_unpacklo_epi8(one, zero);
        two = _mm_unpacklo_epi8(two, zero);
        const __m128i words =
            _mm_load_si128(reinterpret_cast<const __m128i*>(coefficients));
        one = _mm_add_epi16(one, two);
        one = _mm_srli_epi16(one, 0x1);
        one = _mm_add_epi16(one, words);
        coefficients += 8;
        one = _mm_packus_epi16(one, zero);
        first += pitch;
        second += pitch;
        _mm_storel_epi64(reinterpret_cast<__m128i*>(destination), one);
        destination += pitch;
    } while (coefficients < end);
}

// 0x0081693A, 66 bytes. The MMX form of 0x007FD67D: 64 words turned in
// place into the difference against an 8x8 byte block, word = pixel -
// word (`psubw`, wrapping; pixels widened with zero). Both halves of a
// row of words are read before either is written. Pixels step by
// `stride`, the words by 16; eight rows (`dec ecx; jne`). cdecl, three
// words, bare `ret`.
__attribute__((target("mmx"))) void SubtractFromBlock_81693a(
    const unsigned char* pixels, short* inout, int stride) {
    const __m64 zero = _mm_setzero_si64();
    int rows = 8;
    do {
        const __m64 row = *reinterpret_cast<const __m64*>(pixels);
        const __m64 left = *reinterpret_cast<const __m64*>(inout);
        const __m64 right = *reinterpret_cast<const __m64*>(inout + 4);
        const __m64 low = _mm_sub_pi16(_mm_unpacklo_pi8(row, zero), left);
        const __m64 high = _mm_sub_pi16(_mm_unpackhi_pi8(row, zero), right);
        *reinterpret_cast<__m64*>(inout) = low;
        pixels += stride;
        *reinterpret_cast<__m64*>(inout + 4) = high;
        inout += 8;
    } while (--rows != 0);
}

// 0x0081697C, 66 bytes. Two word blocks summed (`paddw`, wrapping) and
// packed with unsigned saturation (`packuswb`) into eight rows of bytes:
// both word blocks step by 16, the destination by `pitch`; eight rows
// (`dec ecx; jne`). Installed at 0x009C6A68 in place of 0x00816CD4, which
// sums into the first block; this one does not write it. cdecl, four
// words, bare `ret`.
__attribute__((target("mmx"))) void AddBlocksThenClamp_81697c(
    const short* first, const short* second, unsigned char* destination,
    int pitch) {
    int rows = 8;
    do {
        const __m64 low =
            _mm_add_pi16(*reinterpret_cast<const __m64*>(first),
                         *reinterpret_cast<const __m64*>(second));
        const __m64 high =
            _mm_add_pi16(*reinterpret_cast<const __m64*>(first + 4),
                         *reinterpret_cast<const __m64*>(second + 4));
        *reinterpret_cast<__m64*>(destination) = _mm_packs_pu16(low, high);
        first += 8;
        second += 8;
        destination += pitch;
    } while (--rows != 0);
}

// 0x008168B1, 84 bytes. The MMX form of 0x007FD57A: two 8x8 byte blocks
// widened with zero, added (`paddw`) and shifted right arithmetically by
// one (`psraw`) into 64 words, the low four stored before the high four.
// Both blocks step by `stride`, the words by 16; eight rows (`dec ecx;
// jne`). cdecl, four words, bare `ret`.
__attribute__((target("mmx"))) void AverageBlocks_8168b1(
    const unsigned char* first, const unsigned char* second, short* out,
    int stride) {
    const __m64 zero = _mm_setzero_si64();
    int rows = 8;
    do {
        const __m64 one = *reinterpret_cast<const __m64*>(first);
        const __m64 two = *reinterpret_cast<const __m64*>(second);
        __m64 low =
            _mm_add_pi16(_mm_unpacklo_pi8(one, zero),
                         _mm_unpacklo_pi8(two, zero));
        __m64 high =
            _mm_add_pi16(_mm_unpackhi_pi8(one, zero),
                         _mm_unpackhi_pi8(two, zero));
        low = _mm_srai_pi16(low, 0x1);
        *reinterpret_cast<__m64*>(out) = low;
        high = _mm_srai_pi16(high, 0x1);
        first += stride;
        second += stride;
        out += 8;
        *reinterpret_cast<__m64*>(out - 4) = high;
    } while (--rows != 0);
}

// 0x008191C8, 99 bytes. The SSE2 form of 0x0081785E (video/dconly.cpp),
// installed in the transform table 0x009C6840 (entries 0 and 1): four
// words of `coefficient` times four of `factor` (`pmullw`), 15 added to
// the first word only (`movd` of 15), shifted right arithmetically by 5,
// the first word spread over all eight (`punpcklwd`, `punpckldq`,
// `punpcklqdq`) and stored aligned (`movdqa`) over the 64 words of
// `output`. cdecl, three words, bare `ret`.
__attribute__((target("sse,sse2"))) void TransformDc_8191c8(
    const short* coefficient, const short* factor, short* output) {
    const __m128i fifteen = _mm_cvtsi32_si128(0xf);
    __m128i value =
        _mm_loadl_epi64(reinterpret_cast<const __m128i*>(coefficient));
    value = _mm_mullo_epi16(
        value, _mm_loadl_epi64(reinterpret_cast<const __m128i*>(factor)));
    value = _mm_add_epi16(value, fifteen);
    value = _mm_srai_epi16(value, 0x5);
    value = _mm_unpacklo_epi16(value, value);
    value = _mm_unpacklo_epi32(value, value);
    value = _mm_unpacklo_epi64(value, value);
    __m128i* const out = reinterpret_cast<__m128i*>(output);
    _mm_store_si128(out, value);
    _mm_store_si128(out + 1, value);
    _mm_store_si128(out + 2, value);
    _mm_store_si128(out + 3, value);
    _mm_store_si128(out + 4, value);
    _mm_store_si128(out + 5, value);
    _mm_store_si128(out + 6, value);
    _mm_store_si128(out + 7, value);
}

// 0x00816820, 104 bytes. The MMX form of 0x007FD6FB
// (video/vp6context.cpp), installed at 0x009C680C: an 8x8 byte block
// copied in two halves of four rows, each half loaded whole (`movq` into
// mm0..mm3) before it is stored, both sides stepping by `stride`. The
// original parks its arguments in its own frame slots first; nothing
// reads them. eax is left holding source + 4 * stride. GCC moves the
// quadwords through general registers (two dwords each, all four rows of
// a half loaded before the first store), so ours leaves the x87 tag word
// untouched. cdecl, three words, bare `ret`.
__attribute__((target("mmx"))) unsigned char* CopyBlock8_816820(
    unsigned char* source, unsigned char* destination, int stride) {
    const __m64 r0 = *reinterpret_cast<const __m64*>(source);
    const __m64 r1 = *reinterpret_cast<const __m64*>(source + stride);
    const __m64 r2 = *reinterpret_cast<const __m64*>(source + stride * 2);
    const __m64 r3 = *reinterpret_cast<const __m64*>(source + stride * 3);
    source += stride * 4;
    *reinterpret_cast<__m64*>(destination) = r0;
    *reinterpret_cast<__m64*>(destination + stride) = r1;
    *reinterpret_cast<__m64*>(destination + stride * 2) = r2;
    *reinterpret_cast<__m64*>(destination + stride * 3) = r3;
    destination += stride * 4;
    const __m64 r4 = *reinterpret_cast<const __m64*>(source);
    const __m64 r5 = *reinterpret_cast<const __m64*>(source + stride);
    const __m64 r6 = *reinterpret_cast<const __m64*>(source + stride * 2);
    const __m64 r7 = *reinterpret_cast<const __m64*>(source + stride * 3);
    *reinterpret_cast<__m64*>(destination) = r4;
    *reinterpret_cast<__m64*>(destination + stride) = r5;
    *reinterpret_cast<__m64*>(destination + stride * 2) = r6;
    *reinterpret_cast<__m64*>(destination + stride * 3) = r7;
    return source;
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0081801f, nfs::video::AddDcThenClamp_81801f);
NFS_DIAGNOSTIC_CODE(0x0081801f, nfs::video::AddDcThenClamp_81801f);
NFS_BIND_CODE(0x00818056, nfs::video::AddPredictorThenClamp_818056);
NFS_DIAGNOSTIC_CODE(0x00818056, nfs::video::AddPredictorThenClamp_818056);
NFS_BIND_CODE(0x008180a1, nfs::video::AverageThenClamp_8180a1);
NFS_DIAGNOSTIC_CODE(0x008180a1, nfs::video::AverageThenClamp_8180a1);
NFS_BIND_CODE(0x0081882a, nfs::video::AddPredictorThenClamp_81882a);
NFS_DIAGNOSTIC_CODE(0x0081882a, nfs::video::AddPredictorThenClamp_81882a);
NFS_BIND_CODE(0x0081886f, nfs::video::AverageThenClamp_81886f);
NFS_DIAGNOSTIC_CODE(0x0081886f, nfs::video::AverageThenClamp_81886f);
NFS_BIND_CODE(0x0081693a, nfs::video::SubtractFromBlock_81693a);
NFS_DIAGNOSTIC_CODE(0x0081693a, nfs::video::SubtractFromBlock_81693a);
NFS_BIND_CODE(0x0081697c, nfs::video::AddBlocksThenClamp_81697c);
NFS_DIAGNOSTIC_CODE(0x0081697c, nfs::video::AddBlocksThenClamp_81697c);
NFS_BIND_CODE(0x008168b1, nfs::video::AverageBlocks_8168b1);
NFS_DIAGNOSTIC_CODE(0x008168b1, nfs::video::AverageBlocks_8168b1);
NFS_BIND_CODE(0x008191c8, nfs::video::TransformDc_8191c8);
NFS_DIAGNOSTIC_CODE(0x008191c8, nfs::video::TransformDc_8191c8);
NFS_BIND_CODE(0x00816820, nfs::video::CopyBlock8_816820);
NFS_DIAGNOSTIC_CODE(0x00816820, nfs::video::CopyBlock8_816820);
