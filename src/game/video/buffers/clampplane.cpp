#include <emmintrin.h>
#include <mmintrin.h>

#include "core/hook.h"
#include "core/original.h"

// Plane routines of the movie decoder that 0x00801939
// (video/decoderroutines.cpp) installs: the clamped plane copies (SSE2 and
// MMX) at 0x009C6AC8 and the MMX block copy at 0x009C6AC0.

namespace nfs::video {

namespace {

template <typename T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

}  // namespace

// 0x0080F460, 214 bytes. Copies a plane of the frame at descriptor +0x78
// from byte offset `from` to byte offset `to`, clamping every byte into
// low..255-high: with three 16-byte constants (low at [ebp-0x40], the byte
// sum low + high at [ebp-0x30], high at [ebp-0x20]) x -sat low, +sat sum,
// -sat high, unsigned saturation. Width in bytes = [+0x90] * 8, rows =
// [+0x94] * 8 (none when not positive, signed `jle`), both rows step by
// [+0x98]. Per row 16 bytes a turn, the first unconditional, then `cmp
// eax,ecx; jl` (signed). Loads and stores aligned (`movdqa`). cdecl, five
// words, bare `ret`.
__attribute__((target("sse,sse2"))) void ClampPlane_80f460(
    void* descriptor, unsigned char low, unsigned char high, int from,
    int to) {
    const int width = At<int>(descriptor, 0x90) << 3;
    unsigned char* const base = At<unsigned char*>(descriptor, 0x78);
    unsigned char* source = base + from;
    unsigned char* target = base + to;
    const int pitch = At<int>(descriptor, 0x98);
    int rows = At<int>(descriptor, 0x94) << 3;
    const __m128i sum =
        _mm_set1_epi8(static_cast<char>(static_cast<unsigned char>(
            low + high)));
    const __m128i ceiling = _mm_set1_epi8(static_cast<char>(high));
    const __m128i floor = _mm_set1_epi8(static_cast<char>(low));
    if (rows <= 0) {
        return;
    }
    do {
        int x = 0;
        do {
            __m128i pixels = _mm_load_si128(
                reinterpret_cast<const __m128i*>(source + x));
            pixels = _mm_subs_epu8(pixels, floor);
            pixels = _mm_adds_epu8(pixels, sum);
            pixels = _mm_subs_epu8(pixels, ceiling);
            _mm_store_si128(reinterpret_cast<__m128i*>(target + x), pixels);
            x += 0x10;
        } while (x < width);
        source += pitch;
        target += pitch;
    } while (--rows != 0);
}

// 0x0080F536, 203 bytes. The MMX form of 0x0080F460: eight bytes a turn
// (`movq`, `psubusb`/`paddusb` on mm registers), the same constants, the
// same loops. No `emms`: the MMX state is left to the caller. cdecl, five
// words, bare `ret`.
__attribute__((target("mmx,sse"))) void ClampPlane_80f536(
    void* descriptor, unsigned char low, unsigned char high, int from,
    int to) {
    const int width = At<int>(descriptor, 0x90) << 3;
    unsigned char* const base = At<unsigned char*>(descriptor, 0x78);
    unsigned char* source = base + from;
    unsigned char* target = base + to;
    const int pitch = At<int>(descriptor, 0x98);
    int rows = At<int>(descriptor, 0x94) << 3;
    const __m64 sum = _mm_set1_pi8(static_cast<char>(
        static_cast<unsigned char>(low + high)));
    const __m64 ceiling = _mm_set1_pi8(static_cast<char>(high));
    const __m64 floor = _mm_set1_pi8(static_cast<char>(low));
    if (rows <= 0) {
        return;
    }
    do {
        int x = 0;
        do {
            __m64 pixels = *reinterpret_cast<const __m64*>(source + x);
            pixels = _mm_subs_pu8(pixels, floor);
            pixels = _mm_adds_pu8(pixels, sum);
            pixels = _mm_subs_pu8(pixels, ceiling);
            *reinterpret_cast<__m64*>(target + x) = pixels;
            x += 0x8;
        } while (x < width);
        source += pitch;
        target += pitch;
    } while (--rows != 0);
}

// 0x00813A2F, 31 bytes. Copies `bytes` bytes from `source` to `source +
// offset`, eight at a time through mm0 (`movq` load, `movq` store), front
// to back, the first eight unconditional, then `sub edx,8; jg` (signed:
// again while more than eight were left). No `emms`. cdecl, three words,
// bare `ret`.
__attribute__((target("mmx"))) void CopyBlocks_813a2f(unsigned char* source,
                                                       int offset,
                                                       int bytes) {
    bool again;
    do {
        const __m64 word = *reinterpret_cast<const __m64*>(source);
        *reinterpret_cast<__m64*>(source + offset) = word;
        source += 8;
        again = bytes > 8;
        bytes -= 8;
    } while (again);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0080f460, nfs::video::ClampPlane_80f460);
NFS_DIAGNOSTIC_CODE(0x0080f460, nfs::video::ClampPlane_80f460);
NFS_BIND_CODE(0x0080f536, nfs::video::ClampPlane_80f536);
NFS_DIAGNOSTIC_CODE(0x0080f536, nfs::video::ClampPlane_80f536);
NFS_BIND_CODE(0x00813a2f, nfs::video::CopyBlocks_813a2f);
NFS_DIAGNOSTIC_CODE(0x00813a2f, nfs::video::CopyBlocks_813a2f);
