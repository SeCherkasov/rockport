#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "core/preserve.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_simd_filter_constants.h"

// The MMX four-tap sub-pixel kernels of the movie decoder; belongs next to
// video/predictsimd.cpp (their SSE2 forms 0x0081810F and 0x008181AE).
// 0x0081788D and 0x00817960 are reached by address from 0x00817D6F
// (video/fetchandblend.cpp) and 0x00817DB4 (video/predictscratch.cpp);
// 0x00817A24 and 0x00817AF7, their forms with wrapping sums, have no
// caller and no reference in the image and are placed here by content.
//
// All four take (source, destination, pitch, unused, rows,
// destinationStep, weights), cdecl, seven words, bare `ret`; the fourth
// word is not read. The weights are the four-word rows +0x00, +0x10,
// +0x20 and +0x30 of `weights`, loaded once (`movq`). A row is two halves
// of four output bytes (+0 and +4): every tap is a source quadword
// widened with zero (`punpcklbw`, low four bytes), multiplied by its
// weight row (`pmullw`, low word) and summed; the words of 0x40 at
// 0x0090B430 are added, the sum shifted right arithmetically by 7
// (`psraw`), packed against zero with unsigned saturation (`packuswb`)
// and its low dword stored (`movd`). `rows` turns (`dec ecx; jne`, the
// first unconditional). None executes `emms`.

namespace nfs::video {
namespace {

// A dword stored at any byte address.
using Word_81788d = int __attribute__((may_alias, aligned(1)));

__attribute__((target("mmx"))) inline __m64 Load_81788d(const void* at) {
    return *reinterpret_cast<const __m64*>(at);
}

// One tap: the low four bytes of `row` widened and multiplied.
__attribute__((target("mmx"))) inline __m64 Tap_81788d(__m64 row,
                                                        __m64 weight) {
    return _mm_mullo_pi16(_mm_unpacklo_pi8(row, _mm_setzero_si64()),
                          weight);
}

// Rounding, scale, pack and store of one half.
__attribute__((target("mmx"))) inline void Put_81788d(unsigned char* at,
                                                       __m64 sum,
                                                       bool saturate) {
    const __m64 round = Load_81788d(SimdFilterConstants().mmxPrediction.rounding.words);
    sum = saturate ? _mm_adds_pi16(sum, round) : _mm_add_pi16(sum, round);
    sum = _mm_srai_pi16(sum, 0x7);
    *reinterpret_cast<Word_81788d*>(at) =
        _mm_cvtsi64_si32(_mm_packs_pu16(sum, _mm_setzero_si64()));
}

}  // namespace

// 0x0081788D, 211 bytes. Four taps across each row, summed with SIGNED
// SATURATION (`paddsw`) in the order -1, +2, 0, +1: the quadword at
// source - 1 gives tap -1 and, shifted right by 24 bits (`psrlq`), tap
// +2; the quadword at source gives tap 0 and, shifted by 8, tap +1. The
// source steps by `pitch` (read from the frame each turn), the
// destination by `destinationStep`.
__attribute__((target("mmx"))) void FilterAcross4Body_81788d(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int unused, int rows, int destinationStep,
    const short* weights) {
    const __m64 w0 = Load_81788d(weights);
    const __m64 w1 = Load_81788d(weights + 8);
    const __m64 w2 = Load_81788d(weights + 0x10);
    const __m64 w3 = Load_81788d(weights + 0x18);
    const unsigned char* cursor = source - 1;
    do {
        for (int half = 0; half < 8; half += 4) {
            const __m64 before = Load_81788d(cursor + half);
            __m64 sum = Tap_81788d(before, w0);
            sum = _mm_adds_pi16(
                sum, Tap_81788d(_mm_srli_si64(before, 0x18), w3));
            const __m64 here = Load_81788d(cursor + half + 1);
            sum = _mm_adds_pi16(sum, Tap_81788d(here, w1));
            sum = _mm_adds_pi16(sum,
                                Tap_81788d(_mm_srli_si64(here, 0x8), w2));
            Put_81788d(destination + half, sum, true);
        }
        cursor += pitch;
        destination += destinationStep;
    } while (--rows != 0);
}

// The caller 0x00817D6F sets edx to 8 before the call and pushes it four
// times after it; the original never writes edx, so the thunk stands on it.
NFS_KEEP_EDX_CDECL(7, FilterAcross4_81788d,
                   (const unsigned char*, unsigned char*, int, int, int, int,
                    const short*),
                   FilterAcross4Body_81788d)

// 0x00817960, 196 bytes. Four taps down each column, summed with SIGNED
// SATURATION (`paddsw`) in the order -1, +2, 0, +1: the rows source -
// pitch, source + 2 * pitch, source and source + pitch. The source steps
// by `pitch` (read once), the destination by `destinationStep`.
__attribute__((target("mmx"))) void FilterDown4_817960(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int unused, int rows, int destinationStep,
    const short* weights) {
    const __m64 w0 = Load_81788d(weights);
    const __m64 w1 = Load_81788d(weights + 8);
    const __m64 w2 = Load_81788d(weights + 0x10);
    const __m64 w3 = Load_81788d(weights + 0x18);
    const unsigned char* cursor = source;
    do {
        for (int half = 0; half < 8; half += 4) {
            const unsigned char* const at = cursor + half;
            __m64 sum = Tap_81788d(Load_81788d(at - pitch), w0);
            sum = _mm_adds_pi16(
                sum, Tap_81788d(Load_81788d(at + pitch * 2), w3));
            sum = _mm_adds_pi16(sum, Tap_81788d(Load_81788d(at), w1));
            sum = _mm_adds_pi16(sum,
                                Tap_81788d(Load_81788d(at + pitch), w2));
            Put_81788d(destination + half, sum, true);
        }
        cursor += pitch;
        destination += destinationStep;
    } while (--rows != 0);
}

// 0x00817A24, 211 bytes. The form of 0x0081788D with wrapping sums
// (`paddw`, the rounding too): one quadword at source - 1 per half gives
// the taps -1, 0, +1 and +2 by shifts of 0, 8, 16 and 24 bits, in that
// order.
__attribute__((target("mmx"))) void FilterAcross4_817a24(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int unused, int rows, int destinationStep,
    const short* weights) {
    const __m64 w0 = Load_81788d(weights);
    const __m64 w1 = Load_81788d(weights + 8);
    const __m64 w2 = Load_81788d(weights + 0x10);
    const __m64 w3 = Load_81788d(weights + 0x18);
    const unsigned char* cursor = source - 1;
    do {
        for (int half = 0; half < 8; half += 4) {
            __m64 bytes = Load_81788d(cursor + half);
            __m64 sum = Tap_81788d(bytes, w0);
            bytes = _mm_srli_si64(bytes, 0x8);
            sum = _mm_add_pi16(sum, Tap_81788d(bytes, w1));
            bytes = _mm_srli_si64(bytes, 0x8);
            sum = _mm_add_pi16(sum, Tap_81788d(bytes, w2));
            bytes = _mm_srli_si64(bytes, 0x8);
            sum = _mm_add_pi16(sum, Tap_81788d(bytes, w3));
            Put_81788d(destination + half, sum, false);
        }
        cursor += pitch;
        destination += destinationStep;
    } while (--rows != 0);
}

// 0x00817AF7, 198 bytes. The form of 0x00817960 with wrapping sums
// (`paddw`, the rounding too): the rows source - pitch, source, source +
// pitch and source + 2 * pitch, in that order.
__attribute__((target("mmx"))) void FilterDown4_817af7(
    const unsigned char* source, unsigned char* destination, int pitch,
    [[maybe_unused]] int unused, int rows, int destinationStep,
    const short* weights) {
    const __m64 w0 = Load_81788d(weights);
    const __m64 w1 = Load_81788d(weights + 8);
    const __m64 w2 = Load_81788d(weights + 0x10);
    const __m64 w3 = Load_81788d(weights + 0x18);
    const unsigned char* cursor = source;
    do {
        for (int half = 0; half < 8; half += 4) {
            const unsigned char* const at = cursor + half;
            __m64 sum = Tap_81788d(Load_81788d(at - pitch), w0);
            sum = _mm_add_pi16(sum, Tap_81788d(Load_81788d(at), w1));
            sum = _mm_add_pi16(sum, Tap_81788d(Load_81788d(at + pitch), w2));
            sum = _mm_add_pi16(sum,
                               Tap_81788d(Load_81788d(at + pitch * 2), w3));
            Put_81788d(destination + half, sum, false);
        }
        cursor += pitch;
        destination += destinationStep;
    } while (--rows != 0);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0081788d, nfs::video::FilterAcross4_81788d);
NFS_DIAGNOSTIC_CODE(0x0081788d, nfs::video::FilterAcross4_81788d);
NFS_BIND_CODE(0x00817960, nfs::video::FilterDown4_817960);
NFS_DIAGNOSTIC_CODE(0x00817960, nfs::video::FilterDown4_817960);
NFS_BIND_CODE(0x00817a24, nfs::video::FilterAcross4_817a24);
NFS_DIAGNOSTIC_CODE(0x00817a24, nfs::video::FilterAcross4_817a24);
NFS_BIND_CODE(0x00817af7, nfs::video::FilterDown4_817af7);
NFS_DIAGNOSTIC_CODE(0x00817af7, nfs::video::FilterDown4_817af7);
