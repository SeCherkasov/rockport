#include <mmintrin.h>

#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/video/original_data/objects.h"

// The four MMX row routines of the movie player that pack to a 16-bit
// surface; belongs next to video/colourrows.cpp (0x007F91BD). Their one
// caller is video/blenddispatch.cpp (0x007F95C3), which calls each by
// address and executes `emms` after the loop; none of them does.
//
// All four end in the same packing: the eight bytes are raised by the
// working colour at 0x009BEE08 with unsigned saturation (`paddusb`), then
// one copy is masked with 0x009BDDE0 and multiplied pairwise by the words
// at 0x009BDDE8 (`pmaddwd`), the other masked with 0x009BEE00 and shifted
// right by 11 per dword, the two or-ed, and the result or-ed with itself
// shifted right by 16 over the whole quadword; its low dword is stored.
// The four words are loaded once before the loop (the caller flips the
// working colour between rows, never during one).

namespace nfs::video {
namespace {

__attribute__((target("mmx"))) inline __m64 Quad_7f9227(unsigned address) {
    return *reinterpret_cast<const __m64*>(address);
}

// 0x007F929C..0x007F92C2 (and the same run in the three others).
__attribute__((target("mmx"))) inline int PackPixels_7f9227(
    __m64 bytes, __m64 colour, __m64 lowMask, __m64 weights,
    __m64 highMask) {
    bytes = _mm_adds_pu8(bytes, colour);
    __m64 high = bytes;
    bytes = _mm_and_si64(bytes, lowMask);
    bytes = _mm_madd_pi16(bytes, weights);
    high = _mm_and_si64(high, highMask);
    high = _mm_srli_pi32(high, 0xb);
    bytes = _mm_or_si64(bytes, high);
    const __m64 copy = bytes;
    bytes = _mm_srli_si64(bytes, 0x10);
    bytes = _mm_or_si64(bytes, copy);
    return _mm_cvtsi64_si32(bytes);
}

// One dword at `source` halved per byte: shifted right by one per dword and
// masked with the 0x7F bytes at 0x00909E48.
__attribute__((target("mmx"))) inline __m64 HalfBytes_7f939e(
    const unsigned char* source, __m64 sevenBits) {
    __m64 value = _mm_cvtsi32_si64(*reinterpret_cast<const int*>(source));
    value = _mm_srli_pi32(value, 0x1);
    return _mm_and_si64(value, sevenBits);
}

}  // namespace

// 0x007F9227, 166 bytes. Converts one row, one output dword per two luma
// samples: one byte of each chroma plane picks a four-word entry of
// 0x00908E48 and of 0x00909648, summed (`paddw`); two luma bytes pick two
// entries of 0x00908648, each added to the sum (`paddw`), packed to eight
// bytes with unsigned saturation (`packuswb`, first luma low) and packed
// to 16-bit pixels as described above. The output steps by 4 until it
// equals `end` (`cmp; jne`, the first turn unconditional). cdecl, five
// words, bare `ret`.
__attribute__((target("mmx"))) void ConvertRow16_7f9227(
    const unsigned char* luma, const unsigned char* first,
    const unsigned char* second, unsigned char* out,
    const unsigned char* end) {
    const __m64 colour = Quad_7f9227(NFS_AT(bss_009BEE08));
    const __m64 lowMask = Quad_7f9227(NFS_AT(bss_009BDDE0));
    const __m64 weights = Quad_7f9227(NFS_AT(bss_009BDDE8));
    const __m64 highMask = Quad_7f9227(NFS_AT(bss_009BEE00));
    const __m64* const lumaTable =
        reinterpret_cast<const __m64*>(NFS_AT(data_00908648));
    const __m64* const firstTable =
        reinterpret_cast<const __m64*>(NFS_AT(data_00908E48));
    const __m64* const secondTable =
        reinterpret_cast<const __m64*>(NFS_AT(data_00909648));
    do {
        __m64 chroma = firstTable[*first++];
        const __m64 other = secondTable[*second++];
        chroma = _mm_add_pi16(chroma, other);
        __m64 left = lumaTable[luma[0]];
        __m64 right = lumaTable[luma[1]];
        luma += 2;
        left = _mm_add_pi16(left, chroma);
        right = _mm_add_pi16(right, chroma);
        out += 4;
        const __m64 bytes = _mm_packs_pu16(left, right);
        *reinterpret_cast<int*>(out - 4) =
            PackPixels_7f9227(bytes, colour, lowMask, weights, highMask);
    } while (out != end);
}

// 0x007F92CD, 209 bytes. The same row as 0x007F9227 with every pixel
// written twice across: each luma sum is packed with itself (`packuswb
// mm0,mm0` and `packuswb mm1,mm1`), both halves go through the packing
// above, and the two dwords are stored side by side (first luma first);
// the output steps by 8 until it equals `end` (`cmp; jne`). cdecl, five
// words, bare `ret`.
__attribute__((target("mmx"))) void ConvertRowDoubled16_7f92cd(
    const unsigned char* luma, const unsigned char* first,
    const unsigned char* second, unsigned char* out,
    const unsigned char* end) {
    const __m64 colour = Quad_7f9227(NFS_AT(bss_009BEE08));
    const __m64 lowMask = Quad_7f9227(NFS_AT(bss_009BDDE0));
    const __m64 weights = Quad_7f9227(NFS_AT(bss_009BDDE8));
    const __m64 highMask = Quad_7f9227(NFS_AT(bss_009BEE00));
    const __m64* const lumaTable =
        reinterpret_cast<const __m64*>(NFS_AT(data_00908648));
    const __m64* const firstTable =
        reinterpret_cast<const __m64*>(NFS_AT(data_00908E48));
    const __m64* const secondTable =
        reinterpret_cast<const __m64*>(NFS_AT(data_00909648));
    do {
        __m64 chroma = firstTable[*first++];
        const __m64 other = secondTable[*second++];
        chroma = _mm_add_pi16(chroma, other);
        __m64 left = lumaTable[luma[0]];
        __m64 right = lumaTable[luma[1]];
        luma += 2;
        left = _mm_add_pi16(left, chroma);
        right = _mm_add_pi16(right, chroma);
        out += 8;
        left = _mm_packs_pu16(left, left);
        right = _mm_packs_pu16(right, right);
        const int leftPixels =
            PackPixels_7f9227(left, colour, lowMask, weights, highMask);
        const int rightPixels =
            PackPixels_7f9227(right, colour, lowMask, weights, highMask);
        reinterpret_cast<int*>(out - 8)[0] = leftPixels;
        reinterpret_cast<int*>(out - 8)[1] = rightPixels;
    } while (out != end);
}

// 0x007F939E, 130 bytes. Writes one row out of a scratch row of four-byte
// samples (0x009BDDF0/0x009BEE10, filled by 0x007F91BD), two samples per
// output dword: the low dword of the eight bytes is the halved previous
// sample plus the halved current one (`paddb`, wrapping; the halving is
// `psrld 1` masked with the 0x7F bytes at 0x00909E48), the high dword the
// current sample as it is (`psllq 32`, then `paddd` onto zero); then the
// packing above. The halved sample is carried into the next turn; the
// first turn pairs the first sample with itself (read twice, 0x007F93CD
// and 0x007F93D7). The source steps by 4, the output by 4 until it equals
// `end` (`cmp; jne`). cdecl, three words, bare `ret`.
__attribute__((target("mmx"))) void EmitRow16_7f939e(
    const unsigned char* source, unsigned char* out,
    const unsigned char* end) {
    const __m64 sevenBits = Quad_7f9227(NFS_AT(data_00909E48));
    const __m64 colour = Quad_7f9227(NFS_AT(bss_009BEE08));
    const __m64 lowMask = Quad_7f9227(NFS_AT(bss_009BDDE0));
    const __m64 weights = Quad_7f9227(NFS_AT(bss_009BDDE8));
    // Read through a pointer: GCC otherwise spills this mask as two
    // dword loads of 0x009BEE00 and 0x009BEE04.
    const __m64* const highMask =
        ::nfs::OpaqueAt<const __m64>(NFS_AT(bss_009BEE00));
    __m64 previous = HalfBytes_7f939e(source, sevenBits);
    do {
        __m64 raw = _mm_cvtsi32_si64(*reinterpret_cast<const int*>(source));
        const __m64 current = HalfBytes_7f939e(source, sevenBits);
        source += 4;
        __m64 bytes = _mm_add_pi8(previous, current);
        raw = _mm_slli_si64(raw, 0x20);
        bytes = _mm_add_pi32(bytes, raw);
        out += 4;
        *reinterpret_cast<int*>(out - 4) =
            PackPixels_7f9227(bytes, colour, lowMask, weights, *highMask);
        previous = current;
    } while (out != end);
}

// 0x007F9420, 172 bytes. Writes the row between two scratch rows: per turn
// the halved samples of `upper` and `lower` are added (`paddb`) into the
// blend; the low dword of the eight bytes is the carried value plus the
// halved blend, the high dword the blend itself (`psllq 32`, `paddd`);
// then the packing above, and the halved blend is carried into the next
// turn. Before the loop the carried value is the first blend NOT halved
// again (0x007F9454..0x007F9468), as in the original. Both sources step by
// 4, the output by 4 until it equals `end` (`cmp; jne`). cdecl, four
// words, bare `ret`.
__attribute__((target("mmx"))) void BlendRow16_7f9420(
    const unsigned char* upper, const unsigned char* lower,
    unsigned char* out, const unsigned char* end) {
    const __m64 sevenBits = Quad_7f9227(NFS_AT(data_00909E48));
    const __m64 colour = Quad_7f9227(NFS_AT(bss_009BEE08));
    const __m64 lowMask = Quad_7f9227(NFS_AT(bss_009BDDE0));
    const __m64 weights = Quad_7f9227(NFS_AT(bss_009BDDE8));
    // Read through a pointer: GCC otherwise spills this mask as two
    // dword loads of 0x009BEE00 and 0x009BEE04.
    const __m64* const highMask =
        ::nfs::OpaqueAt<const __m64>(NFS_AT(bss_009BEE00));
    __m64 carried = _mm_add_pi8(HalfBytes_7f939e(upper, sevenBits),
                                HalfBytes_7f939e(lower, sevenBits));
    do {
        const __m64 top = HalfBytes_7f939e(upper, sevenBits);
        __m64 blend = HalfBytes_7f939e(lower, sevenBits);
        upper += 4;
        blend = _mm_add_pi8(blend, top);
        lower += 4;
        __m64 whole = blend;
        blend = _mm_srli_pi32(blend, 0x1);
        blend = _mm_and_si64(blend, sevenBits);
        __m64 bytes = _mm_add_pi8(carried, blend);
        whole = _mm_slli_si64(whole, 0x20);
        bytes = _mm_add_pi32(bytes, whole);
        out += 4;
        *reinterpret_cast<int*>(out - 4) =
            PackPixels_7f9227(bytes, colour, lowMask, weights, *highMask);
        carried = blend;
    } while (out != end);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x007f9227, nfs::video::ConvertRow16_7f9227);
NFS_DIAGNOSTIC_CODE(0x007f9227, nfs::video::ConvertRow16_7f9227);
NFS_BIND_CODE(0x007f92cd, nfs::video::ConvertRowDoubled16_7f92cd);
NFS_DIAGNOSTIC_CODE(0x007f92cd, nfs::video::ConvertRowDoubled16_7f92cd);
NFS_BIND_CODE(0x007f939e, nfs::video::EmitRow16_7f939e);
NFS_DIAGNOSTIC_CODE(0x007f939e, nfs::video::EmitRow16_7f939e);
NFS_BIND_CODE(0x007f9420, nfs::video::BlendRow16_7f9420);
NFS_DIAGNOSTIC_CODE(0x007f9420, nfs::video::BlendRow16_7f9420);
