#include <emmintrin.h>
#include <mmintrin.h>
#include <xmmintrin.h>

#include "core/hook.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"
#include "game/video/vp6/vp6_scan_tables.h"

// The block quantiser of the movie codec, in its SSE2 and its MMX form.
// Same layout as the transforms of video/vp6block.cpp: the byte table
// 0x008C47B8 picks a 256-byte row of the context.

namespace nfs::video {

namespace {

template <typename T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <typename T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// The part after the vector loop, the same in both forms (0x00806B08..
// 0x00806BBB and 0x00806C5E..0x00806D11). `row` is context + 256 * the
// table byte; `scale` its word at +0x190; `run` counts the zeros since the
// last kept coefficient.
//
// DC: v = coefficient 0 (signed halfword), c = [row+0x590]. v >= c
// (`cmp; jl` past it): out[0] = ((row[0x390] + v) * scale) >> 16; else
// v > -c (`neg; cmp; jg`): the dead zone, run = 1 and out[0] stays 0;
// else out[0] = ((v - row[0x390]) * scale + 0xFFFF) >> 16. Products are
// 32-bit `imul`, shifts arithmetic.
//
// AC: for the 63 AC positions in the quantizer scan order, the
// vector result q (`movzx`) at that position: q == 0 -> run += 1; else
// |coefficient| (`cdq; xor; sub`) < [row + 4*run + 0x790] + [row +
// 4*position + 0x590] (signed `jl`) -> run += 1; else run = 0 and out[k]
// = q, k the sequential index.
inline void Finish_806a60(unsigned char* row, const short* coefficients,
                          short* out, const unsigned short* quantised) {
    const int scale = At<int>(row, 0x190);
    int run = 0;
    const int dc = coefficients[0];
    const int cut = At<int>(row, 0x590);
    if (dc >= cut) {
        const unsigned product =
            static_cast<unsigned>(At<int>(row, 0x390) + dc) *
            static_cast<unsigned>(scale);
        out[0] = static_cast<short>(static_cast<int>(product) >> 16);
    } else if (dc > -cut) {
        run = 1;
    } else {
        const unsigned product =
            static_cast<unsigned>(dc - At<int>(row, 0x390)) *
                static_cast<unsigned>(scale) +
            0xffffu;
        out[0] = static_cast<short>(static_cast<int>(product) >> 16);
    }
    short* slot = out + 1;
    for (unsigned k = 1; k < vp6_scan::kCoefficientCount; ++k) {
        const unsigned position = vp6_scan::quantizerScan[k];
        const unsigned value = quantised[position];
        if (value == 0) {
            ++run;
        } else {
            const int coefficient = coefficients[position];
            const int magnitude = coefficient < 0 ? -coefficient : coefficient;
            if (magnitude < At<int>(row, 0x790u + 4u * run) +
                                At<int>(row, 0x590u + 4u * position)) {
                ++run;
            } else {
                run = 0;
                *slot = static_cast<short>(value);
            }
        }
        ++slot;
    }
}

}  // namespace

// 0x00806A60, 356 bytes. Quantises a block of 64 coefficients (16-aligned,
// `movdqa`) into `out` (16-aligned, zeroed first). 0x00806AB5..0x00806B06:
// with the eight halfwords of rounding at context+0x8 and of multiplier at
// context+0x18 (`movdqu`), each coefficient x, s = x >> 15: q = (((x ^ s) -
// s) + round, wrapping) * mul, high half unsigned (`pmulhuw`), then
// (q ^ s) - s, into a 16-aligned local. Then Finish_806a60. The byte
// argument picks the row. No caller in the image. cdecl, four words, bare
// `ret`.
__attribute__((target("sse,sse2"))) void Quantise_806a60(
    unsigned char* context, const short* coefficients, short* out,
    unsigned char kind) {
    unsigned char* const row =
        context + Global<unsigned char>(NFS_AT(rdata_008C47B8) + kind) * 0x100u;
    alignas(16) unsigned short quantised[64];
    const __m128i round = _mm_loadu_si128(
        reinterpret_cast<const __m128i*>(context + 0x8));
    const __m128i multiplier = _mm_loadu_si128(
        reinterpret_cast<const __m128i*>(context + 0x18));
    const __m128i zero = _mm_setzero_si128();
    for (unsigned i = 0; i < 64; i += 8) {
        __m128i value = _mm_load_si128(
            reinterpret_cast<const __m128i*>(coefficients + i));
        const __m128i sign = _mm_srai_epi16(value, 0xf);
        value = _mm_xor_si128(value, sign);
        value = _mm_sub_epi16(value, sign);
        value = _mm_add_epi16(value, round);
        value = _mm_mulhi_epu16(value, multiplier);
        value = _mm_xor_si128(value, sign);
        value = _mm_sub_epi16(value, sign);
        _mm_store_si128(reinterpret_cast<__m128i*>(quantised + i), value);
        _mm_store_si128(reinterpret_cast<__m128i*>(out + i), zero);
    }
    Finish_806a60(row, coefficients, out, quantised);
}

// 0x00806BC4, 342 bytes. The MMX form of 0x00806A60: four halfwords a turn
// (`movq`), rounding and multiplier from the first four halfwords at
// context+0x8 and +0x18, `pmulhuw` on mm registers, the same tail. There
// is no `emms` anywhere in it: the MMX state is left to the caller. No
// caller in the image. cdecl, four words, bare `ret`.
__attribute__((target("mmx,sse"))) void Quantise_806bc4(
    unsigned char* context, const short* coefficients, short* out,
    unsigned char kind) {
    unsigned char* const row =
        context + Global<unsigned char>(NFS_AT(rdata_008C47B8) + kind) * 0x100u;
    alignas(16) unsigned short quantised[64];
    const __m64 round = *reinterpret_cast<const __m64*>(context + 0x8);
    const __m64 multiplier = *reinterpret_cast<const __m64*>(context + 0x18);
    const __m64 zero = _mm_setzero_si64();
    for (unsigned i = 0; i < 64; i += 4) {
        __m64 value = *reinterpret_cast<const __m64*>(coefficients + i);
        const __m64 sign = _mm_srai_pi16(value, 0xf);
        value = _mm_xor_si64(value, sign);
        value = _mm_sub_pi16(value, sign);
        value = _mm_add_pi16(value, round);
        value = _mm_mulhi_pu16(value, multiplier);
        value = _mm_xor_si64(value, sign);
        value = _mm_sub_pi16(value, sign);
        *reinterpret_cast<__m64*>(quantised + i) = value;
        *reinterpret_cast<__m64*>(out + i) = zero;
    }
    Finish_806a60(row, coefficients, out, quantised);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x00806a60, nfs::video::Quantise_806a60);
NFS_DIAGNOSTIC_CODE(0x00806a60, nfs::video::Quantise_806a60);
NFS_BIND_CODE(0x00806bc4, nfs::video::Quantise_806bc4);
NFS_DIAGNOSTIC_CODE(0x00806bc4, nfs::video::Quantise_806bc4);
