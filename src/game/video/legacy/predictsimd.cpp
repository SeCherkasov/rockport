#include <emmintrin.h>
#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"

// The sub-pixel prediction kernels of the movie decoder: SSE2 of the third
// routine set, and at the end the MMX ones of the second
// (0x00817BBD, 0x00817C43, 0x00817F21). Reached by address from the two
// choosers: 0x00818638
// (video/predictwide.cpp: 0x00818486, 0x008184E5, 0x008183CA, 0x0081810F,
// 0x008181AE) and 0x00818542 (video/copypicture.cpp: 0x00818240,
// 0x008182A6, 0x0081830A). A weight row is 16-byte aligned (rows of
// 0x0090B770 and 0x0090B870); every tap is the product's low word
// (`pmullw`), the rounding is eight words of 0x40 at 0x0090B760 added
// from memory, the scale an arithmetic shift right by 7 (`psraw`).
// Source rows are read sixteen bytes unaligned (`movdqu`), of which the
// low eight (or those after a `psrldq`) are widened with zero. The byte
// forms store through mm0 (`movdq2q`, then `movq`) and none executes
// `emms`: the MMX state is left to the caller. GCC folds the `movdq2q`
// away and stores the same eight bytes straight from the xmm register,
// so ours leave the x87 tag word as they found it (the caller's `emms`
// then has nothing to undo).

namespace nfs::video {

namespace {

__attribute__((target("sse,sse2"))) inline __m128i Round_818240() {
    return _mm_load_si128(reinterpret_cast<const __m128i*>(SimdFilterConstants().sse2Prediction.rounding.words));
}

// Sixteen source bytes, unaligned.
__attribute__((target("sse,sse2"))) inline __m128i Row_818240(
    const unsigned char* source) {
    return _mm_loadu_si128(reinterpret_cast<const __m128i*>(source));
}

__attribute__((target("sse,sse2"))) inline __m128i Weights_818240(
    const short* weights) {
    return _mm_load_si128(reinterpret_cast<const __m128i*>(weights));
}

// Two taps across a row: the eight bytes at `source` times `left` plus
// the eight after them (`psrldq` by one) times `right` (`paddw`,
// wrapping), rounded and shifted.
__attribute__((target("sse,sse2"))) inline __m128i Across_818240(
    const unsigned char* source, __m128i left, __m128i right,
    __m128i zero) {
    const __m128i bytes = Row_818240(source);
    __m128i sum = _mm_mullo_epi16(_mm_unpacklo_epi8(bytes, zero), left);
    const __m128i next =
        _mm_mullo_epi16(_mm_unpacklo_epi8(_mm_srli_si128(bytes, 0x1), zero),
                        right);
    sum = _mm_add_epi16(sum, next);
    sum = _mm_add_epi16(sum, Round_818240());
    return _mm_srai_epi16(sum, 0x7);
}

// The low eight bytes of `words` packed with unsigned saturation against
// zero, stored through an mm register.
__attribute__((target("mmx,sse,sse2"))) inline void Store_818240(
    unsigned char* destination, __m128i words, __m128i zero) {
    const __m64 bytes = _mm_movepi64_pi64(_mm_packus_epi16(words, zero));
    *reinterpret_cast<__m64*>(destination) = bytes;
}

// The MMX kernels of the second routine set: the rounding is four words of
// 0x40 at 0x0090B430, the weight rows are read eight bytes (`movq`).
__attribute__((target("mmx"))) inline __m64 Round_817bbd() {
    return *reinterpret_cast<const __m64*>(
        SimdFilterConstants().mmxPrediction.rounding.words);
}

// Four output bytes: the low four bytes of `a` times `left` plus those of
// `b` times `right` (`paddw`), rounded, shifted, packed against zero and
// stored as a dword (`movd`).
__attribute__((target("mmx"))) inline void Half_817bbd(
    unsigned char* destination, __m64 a, __m64 b, __m64 left, __m64 right,
    __m64 zero) {
    __m64 sum = _mm_mullo_pi16(_mm_unpacklo_pi8(a, zero), left);
    sum = _mm_add_pi16(sum,
                       _mm_mullo_pi16(_mm_unpacklo_pi8(b, zero), right));
    sum = _mm_add_pi16(sum, Round_817bbd());
    sum = _mm_srai_pi16(sum, 0x7);
    *reinterpret_cast<int*>(destination) =
        _mm_cvtsi64_si32(_mm_packs_pu16(sum, zero));
}

}  // namespace

// 0x00818240, 102 bytes. Two taps across each row (weights `row[0..7]`
// and `row[8..15]`), packed to bytes: `rows` rows, the source stepping by
// `pitch`, the destination by `destinationStep`. The fourth word is not
// read. The loop is `dec ecx; jne` (first turn unconditional). eax is
// left holding `destinationStep` and 0x00818542 answers it on. cdecl,
// seven words, bare `ret`.
__attribute__((target("mmx,sse,sse2"))) unsigned FilterAcross_818240(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int step, int rows, int destinationStep,
    const short* row) {
    const __m128i left = Weights_818240(row);
    const __m128i right = Weights_818240(row + 8);
    const __m128i zero = _mm_setzero_si128();
    do {
        Store_818240(destination, Across_818240(source, left, right, zero),
                     zero);
        source += pitch;
        destination += destinationStep;
    } while (--rows != 0);
    return static_cast<unsigned>(destinationStep);
}

// 0x008182A6, 100 bytes. Two taps down each column: the row at `source`
// times `row[0..7]` plus the row at source + pitch times `row[8..15]`
// (`paddw`), rounded, shifted and packed to bytes; the source steps by
// `pitch`, the destination by `destinationStep`, `rows` turns (`dec ecx;
// jne`). The fourth word is not read. eax is left holding
// `destinationStep`, which 0x00818542 answers on. cdecl, seven words,
// bare `ret`.
__attribute__((target("mmx,sse,sse2"))) unsigned FilterDown_8182a6(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int step, int rows, int destinationStep,
    const short* row) {
    const __m128i top = Weights_818240(row);
    const __m128i bottom = Weights_818240(row + 8);
    const __m128i zero = _mm_setzero_si128();
    do {
        __m128i sum = _mm_mullo_epi16(
            _mm_unpacklo_epi8(Row_818240(source), zero), top);
        const __m128i under = _mm_mullo_epi16(
            _mm_unpacklo_epi8(Row_818240(source + pitch), zero), bottom);
        sum = _mm_add_epi16(sum, under);
        sum = _mm_add_epi16(sum, Round_818240());
        sum = _mm_srai_epi16(sum, 0x7);
        Store_818240(destination, sum, zero);
        source += pitch;
        destination += destinationStep;
    } while (--rows != 0);
    return static_cast<unsigned>(destinationStep);
}

// 0x0081830A, 192 bytes. Two taps across, then two taps down: the first
// row filtered across (`first`) before the loop; per turn the source
// steps by `pitch` first, the kept row times `second[0..7]` plus the new
// row filtered across times `second[8..15]` (`paddw`), rounded, shifted,
// packed to eight bytes and stored; the new row is kept. The destination
// steps by 8 until +0x40 (`cmp; jne`). eax is left holding `second`,
// which 0x00818542 answers on. cdecl, five words, bare `ret`.
__attribute__((target("mmx,sse,sse2"))) unsigned FilterBoth_81830a(
    const unsigned char* source, unsigned char* destination, int pitch,
    const short* first, const short* second) {
    const __m128i left = Weights_818240(first);
    const __m128i right = Weights_818240(first + 8);
    const __m128i zero = _mm_setzero_si128();
    unsigned char* const end = destination + 0x40;
    __m128i kept = Across_818240(source, left, right, zero);
    do {
        source += pitch;
        const __m128i above = _mm_mullo_epi16(kept, Weights_818240(second));
        kept = Across_818240(source, left, right, zero);
        __m128i sum =
            _mm_add_epi16(above,
                          _mm_mullo_epi16(kept, Weights_818240(second + 8)));
        sum = _mm_add_epi16(sum, Round_818240());
        sum = _mm_srai_epi16(sum, 0x7);
        Store_818240(destination, sum, zero);
        destination += 8;
    } while (destination != end);
    return reinterpret_cast<unsigned>(second);
}

// 0x008183CA, 188 bytes. The word form of 0x0081830A: the same two passes,
// the eight words stored unpacked (`movdqu`), the destination stepping by
// 16 until +0x80 (`cmp; jne`). cdecl, five words, bare `ret`.
__attribute__((target("sse,sse2"))) void FilterBoth_8183ca(
    const unsigned char* source, short* destination, int pitch,
    const short* first, const short* second) {
    const __m128i left = Weights_818240(first);
    const __m128i right = Weights_818240(first + 8);
    const __m128i zero = _mm_setzero_si128();
    short* const end = destination + 0x40;
    __m128i kept = Across_818240(source, left, right, zero);
    do {
        source += pitch;
        const __m128i above = _mm_mullo_epi16(kept, Weights_818240(second));
        kept = Across_818240(source, left, right, zero);
        __m128i sum =
            _mm_add_epi16(above,
                          _mm_mullo_epi16(kept, Weights_818240(second + 8)));
        sum = _mm_add_epi16(sum, Round_818240());
        sum = _mm_srai_epi16(sum, 0x7);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(destination), sum);
        destination += 8;
    } while (destination != end);
}

// 0x00818486, 95 bytes. The word form of 0x00818240: two taps across,
// the eight words stored unpacked (`movdqu`); the source steps by `pitch`
// (read from the frame each turn), the destination by `destinationStep`
// bytes, `rows` turns (`dec ecx; jne`). The fourth word is not read.
// cdecl, seven words, bare `ret`.
__attribute__((target("sse,sse2"))) void FilterAcross_818486(
    const unsigned char* source, void* destination, int pitch,
    [[maybe_unused]] int step, int rows, int destinationStep,
    const short* row) {
    const __m128i left = Weights_818240(row);
    const __m128i right = Weights_818240(row + 8);
    const __m128i zero = _mm_setzero_si128();
    unsigned char* out = static_cast<unsigned char*>(destination);
    do {
        _mm_storeu_si128(reinterpret_cast<__m128i*>(out),
                         Across_818240(source, left, right, zero));
        source += pitch;
        out += destinationStep;
    } while (--rows != 0);
}

// 0x008184E5, 93 bytes. The word form of 0x008182A6: two taps down, the
// eight words stored unpacked (`movdqu`); the source steps by `pitch`, the
// destination by `destinationStep` bytes, `rows` turns (`dec ecx; jne`).
// The fourth word is not read. cdecl, seven words, bare `ret`.
__attribute__((target("sse,sse2"))) void FilterDown_8184e5(
    const unsigned char* source, void* destination, int pitch,
    [[maybe_unused]] int step, int rows, int destinationStep,
    const short* row) {
    const __m128i top = Weights_818240(row);
    const __m128i bottom = Weights_818240(row + 8);
    const __m128i zero = _mm_setzero_si128();
    unsigned char* out = static_cast<unsigned char*>(destination);
    do {
        __m128i sum = _mm_mullo_epi16(
            _mm_unpacklo_epi8(Row_818240(source), zero), top);
        const __m128i under = _mm_mullo_epi16(
            _mm_unpacklo_epi8(Row_818240(source + pitch), zero), bottom);
        sum = _mm_add_epi16(sum, under);
        sum = _mm_add_epi16(sum, Round_818240());
        sum = _mm_srai_epi16(sum, 0x7);
        _mm_storeu_si128(reinterpret_cast<__m128i*>(out), sum);
        source += pitch;
        out += destinationStep;
    } while (--rows != 0);
}

// 0x0081810F, 159 bytes. Four taps across each row, packed to bytes: the
// bytes at source - 1, source, source + 1 and source + 2 times the weight
// rows +0x00, +0x10, +0x20 and +0x30 of `row`, summed with SIGNED
// SATURATION (`paddsw`) in the order -1, +2, 0, +1, then the rounding
// (also `paddsw`), shifted and packed. Loads: [source - 1] (and its bytes
// from +3 by `psrldq`), [source] (and its bytes from +1). The source steps
// by `pitch` (read from the frame each turn), the destination by
// `destinationStep`, `rows` turns (`dec ecx; jne`). The fourth word is not
// read. cdecl, seven words, bare `ret`.
__attribute__((target("mmx,sse,sse2"))) void FilterAcross4_81810f(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int step, int rows, int destinationStep,
    const short* row) {
    const __m128i w0 = Weights_818240(row);
    const __m128i w1 = Weights_818240(row + 8);
    const __m128i w2 = Weights_818240(row + 0x10);
    const __m128i w3 = Weights_818240(row + 0x18);
    const __m128i zero = _mm_setzero_si128();
    const unsigned char* cursor = source - 1;
    do {
        const __m128i before = Row_818240(cursor);
        __m128i sum = _mm_mullo_epi16(_mm_unpacklo_epi8(before, zero), w0);
        sum = _mm_adds_epi16(
            sum, _mm_mullo_epi16(
                     _mm_unpacklo_epi8(_mm_srli_si128(before, 0x3), zero),
                     w3));
        const __m128i here = Row_818240(cursor + 1);
        sum = _mm_adds_epi16(
            sum, _mm_mullo_epi16(_mm_unpacklo_epi8(here, zero), w1));
        sum = _mm_adds_epi16(
            sum, _mm_mullo_epi16(
                     _mm_unpacklo_epi8(_mm_srli_si128(here, 0x1), zero),
                     w2));
        sum = _mm_adds_epi16(sum, Round_818240());
        sum = _mm_srai_epi16(sum, 0x7);
        Store_818240(destination, sum, zero);
        cursor += pitch;
        destination += destinationStep;
    } while (--rows != 0);
}

// 0x008181AE, 146 bytes. Four taps down each column, packed to bytes: the
// rows source - pitch, source, source + pitch and source + 2 * pitch
// times the weight rows +0x00, +0x10, +0x20 and +0x30 of `row`, summed
// with SIGNED SATURATION (`paddsw`) in the order -1, +2, 0, +1, then the
// rounding (`paddsw`), shifted and packed. The source steps by `pitch`,
// the destination by `destinationStep`, `rows` turns (`dec ecx; jne`).
// The fourth word is not read. cdecl, seven words, bare `ret`.
__attribute__((target("mmx,sse,sse2"))) void FilterDown4_8181ae(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int step, int rows, int destinationStep,
    const short* row) {
    const __m128i w0 = Weights_818240(row);
    const __m128i w1 = Weights_818240(row + 8);
    const __m128i w2 = Weights_818240(row + 0x10);
    const __m128i w3 = Weights_818240(row + 0x18);
    const __m128i zero = _mm_setzero_si128();
    const unsigned char* cursor = source - pitch;
    do {
        __m128i sum =
            _mm_mullo_epi16(_mm_unpacklo_epi8(Row_818240(cursor), zero), w0);
        cursor += pitch;
        sum = _mm_adds_epi16(
            sum, _mm_mullo_epi16(
                     _mm_unpacklo_epi8(Row_818240(cursor + 2 * pitch), zero),
                     w3));
        sum = _mm_adds_epi16(
            sum,
            _mm_mullo_epi16(_mm_unpacklo_epi8(Row_818240(cursor), zero), w1));
        sum = _mm_adds_epi16(
            sum, _mm_mullo_epi16(
                     _mm_unpacklo_epi8(Row_818240(cursor + pitch), zero),
                     w2));
        sum = _mm_adds_epi16(sum, Round_818240());
        sum = _mm_srai_epi16(sum, 0x7);
        Store_818240(destination, sum, zero);
        destination += destinationStep;
    } while (--rows != 0);
}

// 0x00817BBD, 134 bytes. The MMX two taps across of the second routine
// set, reached from 0x00817CC0 (video/filterprediction.cpp) and 0x00817DB4
// (video/predictscratch.cpp): per row two halves, at source and source +
// 4, each eight bytes a (`movq`) and a shifted right by one byte
// (`psrlq` 8), the low four of each times the four words at `row` and at
// row + 0x10. The source steps by `pitch` (read from the frame each
// turn), the destination by `destinationStep`, `rows` turns (`dec ecx;
// jne`). The fourth word is not read. cdecl, seven words, bare `ret`.
__attribute__((target("mmx"))) void FilterAcross_817bbd(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int step, int rows, int destinationStep,
    const unsigned char* row) {
    const __m64 left = *reinterpret_cast<const __m64*>(row);
    const __m64 right = *reinterpret_cast<const __m64*>(row + 0x10);
    const __m64 zero = _mm_setzero_si64();
    do {
        const __m64 first = *reinterpret_cast<const __m64*>(source);
        Half_817bbd(destination, first, _mm_srli_si64(first, 0x8), left,
                    right, zero);
        const __m64 second = *reinterpret_cast<const __m64*>(source + 4);
        Half_817bbd(destination + 4, second, _mm_srli_si64(second, 0x8),
                    left, right, zero);
        source += pitch;
        destination += destinationStep;
    } while (--rows != 0);
}

// 0x00817C43, 125 bytes. The MMX two taps down of the second routine set
// (same callers as 0x00817BBD): per row two halves, the four bytes at
// source (and source + 4) times the words at `row` plus the four at
// source + pitch (and + 4) times those at row + 0x10. The source steps by
// `pitch`, the destination by `destinationStep`, `rows` turns. The fourth
// word is not read. cdecl, seven words, bare `ret`.
__attribute__((target("mmx"))) void FilterDown_817c43(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int step, int rows, int destinationStep,
    const unsigned char* row) {
    const __m64 top = *reinterpret_cast<const __m64*>(row);
    const __m64 bottom = *reinterpret_cast<const __m64*>(row + 0x10);
    const __m64 zero = _mm_setzero_si64();
    do {
        Half_817bbd(destination, *reinterpret_cast<const __m64*>(source),
                    *reinterpret_cast<const __m64*>(source + pitch), top,
                    bottom, zero);
        Half_817bbd(destination + 4,
                    *reinterpret_cast<const __m64*>(source + 4),
                    *reinterpret_cast<const __m64*>(source + pitch + 4), top,
                    bottom, zero);
        source += pitch;
        destination += destinationStep;
    } while (--rows != 0);
}

// 0x00817F21, 254 bytes. The MMX two passes of the second routine set,
// reached from 0x00817CC0 for a diagonal neighbour. Across: eight bytes
// at the row and eight from +1, the low and high halves each times the
// four words at `first` and at first + 0x10 (`paddw`), rounded (0x0090B430)
// and shifted. The first row is filtered before the loop and kept PACKED
// to bytes (`packuswb`). Per turn the source steps by `pitch` first; the
// kept bytes, widened again, times the words at `second` are added to the
// new row's filtered words (NOT packed) times those at second + 0x10;
// rounded, shifted, packed and stored; the new row, packed, is kept. The
// destination steps by 8 until +0x40 (`cmp; jne`). cdecl, five words,
// bare `ret`.
__attribute__((target("mmx"))) void FilterBoth_817f21(
    const unsigned char* source, unsigned char* destination, int pitch,
    const unsigned char* first, const unsigned char* second) {
    const __m64 left = *reinterpret_cast<const __m64*>(first);
    const __m64 right = *reinterpret_cast<const __m64*>(first + 0x10);
    const __m64 zero = _mm_setzero_si64();
    unsigned char* const end = destination + 0x40;
    __m64 low;
    __m64 high;
    // One row across: `low` and `high` get the rounded, shifted words.
    auto across = [&](const unsigned char* at)
        __attribute__((target("mmx"))) {
        const __m64 here = *reinterpret_cast<const __m64*>(at);
        const __m64 next = *reinterpret_cast<const __m64*>(at + 1);
        low = _mm_mullo_pi16(_mm_unpacklo_pi8(here, zero), left);
        high = _mm_mullo_pi16(_mm_unpackhi_pi8(here, zero), left);
        low = _mm_add_pi16(low,
                           _mm_mullo_pi16(_mm_unpacklo_pi8(next, zero), right));
        high = _mm_add_pi16(
            high, _mm_mullo_pi16(_mm_unpackhi_pi8(next, zero), right));
        low = _mm_add_pi16(low, Round_817bbd());
        low = _mm_srai_pi16(low, 0x7);
        high = _mm_add_pi16(high, Round_817bbd());
        high = _mm_srai_pi16(high, 0x7);
    };
    across(source);
    __m64 kept = _mm_packs_pu16(low, high);
    do {
        source += pitch;
        across(source);
        const __m64 top = *reinterpret_cast<const __m64*>(second);
        const __m64 aboveLow =
            _mm_mullo_pi16(_mm_unpacklo_pi8(kept, zero), top);
        const __m64 aboveHigh =
            _mm_mullo_pi16(_mm_unpackhi_pi8(kept, zero), top);
        kept = _mm_packs_pu16(low, high);
        const __m64 bottom = *reinterpret_cast<const __m64*>(second + 0x10);
        __m64 sumLow = _mm_add_pi16(_mm_mullo_pi16(low, bottom), aboveLow);
        __m64 sumHigh =
            _mm_add_pi16(_mm_mullo_pi16(high, bottom), aboveHigh);
        sumLow = _mm_add_pi16(sumLow, Round_817bbd());
        sumLow = _mm_srai_pi16(sumLow, 0x7);
        sumHigh = _mm_add_pi16(sumHigh, Round_817bbd());
        sumHigh = _mm_srai_pi16(sumHigh, 0x7);
        *reinterpret_cast<__m64*>(destination) =
            _mm_packs_pu16(sumLow, sumHigh);
        destination += 8;
    } while (destination != end);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00818240, nfs::video::FilterAcross_818240);
NFS_DIAGNOSTIC_CODE(0x00818240, nfs::video::FilterAcross_818240);
NFS_BIND_CODE(0x008182a6, nfs::video::FilterDown_8182a6);
NFS_DIAGNOSTIC_CODE(0x008182a6, nfs::video::FilterDown_8182a6);
NFS_BIND_CODE(0x0081830a, nfs::video::FilterBoth_81830a);
NFS_DIAGNOSTIC_CODE(0x0081830a, nfs::video::FilterBoth_81830a);
NFS_BIND_CODE(0x008183ca, nfs::video::FilterBoth_8183ca);
NFS_DIAGNOSTIC_CODE(0x008183ca, nfs::video::FilterBoth_8183ca);
NFS_BIND_CODE(0x00818486, nfs::video::FilterAcross_818486);
NFS_DIAGNOSTIC_CODE(0x00818486, nfs::video::FilterAcross_818486);
NFS_BIND_CODE(0x008184e5, nfs::video::FilterDown_8184e5);
NFS_DIAGNOSTIC_CODE(0x008184e5, nfs::video::FilterDown_8184e5);
NFS_BIND_CODE(0x0081810f, nfs::video::FilterAcross4_81810f);
NFS_DIAGNOSTIC_CODE(0x0081810f, nfs::video::FilterAcross4_81810f);
NFS_BIND_CODE(0x008181ae, nfs::video::FilterDown4_8181ae);
NFS_DIAGNOSTIC_CODE(0x008181ae, nfs::video::FilterDown4_8181ae);
NFS_BIND_CODE(0x00817bbd, nfs::video::FilterAcross_817bbd);
NFS_DIAGNOSTIC_CODE(0x00817bbd, nfs::video::FilterAcross_817bbd);
NFS_BIND_CODE(0x00817c43, nfs::video::FilterDown_817c43);
NFS_DIAGNOSTIC_CODE(0x00817c43, nfs::video::FilterDown_817c43);
NFS_BIND_CODE(0x00817f21, nfs::video::FilterBoth_817f21);
NFS_DIAGNOSTIC_CODE(0x00817f21, nfs::video::FilterBoth_817f21);
