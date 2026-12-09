#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/runtime/thread_random.h"
#include "game/math/scalar/integer_conversion.h"
#include <mmintrin.h>

#include "core/fill.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/x87.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::video {
}  // namespace nfs::video



// The MMX twin of the plane noise of the movie player. Belongs next to
// video/addnoise.cpp (the SSE2 twin, 0x0081271F); the plain one is
// AddNoise_7fcaea in net/addnoise.cpp. The routine table of the codec
// holds it in the slot 0x009C6A7C (video/decoderroutines.cpp).

namespace nfs::video {

namespace {

template <typename T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007FCABB -- the normal density (sigma, mean, x), cdecl, three doubles;
// it ends in `fdivp; ret` and answers wide.
using Density80c664Fn = long double(double sigma, double mean, double x);
// 0x007CBF90 -- the CRT's rand(), cdecl, no words.

// An 8-byte MMX word at any address: `movq` does not care for alignment.
typedef __m64 Unaligned80c664 __attribute__((aligned(1), may_alias));

// The frame of the original: the table of offsets at [ebp-0x980], 0x168
// bytes up to the 0x800 drawn samples at [ebp-0x818]. The rows read up to
// 7 bytes past the run they start from; keeping the two arrays adjacent
// keeps those reads where the original's go.
struct Noise80c664 {
    unsigned char levels[0x168];
    unsigned char samples[0x800];
};

}  // namespace

// 0x0080C664, 11772 bytes. Adds noise to an 8-bit plane, 8 bytes at a
// time with MMX.
//
// Blocks. 0x0080C67F..0x0080F28C (11 kB of the body): the sample array
// [ebp-0x818..ebp-0x18] is first set from a constant initialiser, 0x6A5
// bytes of -2..2 stored one by one and the rest zeroed with `rep stos`.
// Nothing reads it before the draw at 0x0080F379..0x0080F398 overwrites
// all 0x800 bytes, so the initialiser has no effect and is not repeated.
// 0x0080F28D: `emms`. 0x0080F28F..0x0080F398 as in 0x0081271F: offsets
// -32..31 (0x0089EB88, step 1.0 at 0x008942E8, up to 32.0 at 0x008C38A0),
// each repeated density * 256 (0x008C38A8) + 0.5 (0x008987A8) times
// through _ftol, sigma (63 - level) * 0x008C38B0 + 1.0 rounded to double
// (`fstp QWORD` at 0x0080F2AC); the next offset is stored rounded (`fst
// QWORD` at 0x0080F33F) and the test `test ah,0x5` + `jnp` back runs on
// the unrounded sum: loop while sum < 32, unordered leaves. The table is
// zero-padded to 256 (`cmp edi,0x100; jge`, signed); 0x800 samples drawn
// with rand() & 0xFF. 0x0080F39A..0x0080F3EB: with t = the first table
// byte, three 16-byte constants: [ebp-0x840] = the low byte of t * -2
// (`imul dl`, signed), [ebp-0x830] and [ebp-0x850] = -t.
// 0x0080F3EC..0x0080F455: per row (height unsigned, none at zero) a random
// start in the samples, then 8 bytes a turn, the first one unconditional
// (`cmp eax,ecx; jl` at the end, signed): x = p -sat [ebp-0x850], +sat
// [ebp-0x840], -sat [ebp-0x830] (unsigned saturation), then + noise with
// wrap (`paddb`). The row pointer steps by the pitch. No `emms` at the
// end: the original leaves the MMX state as it is. cdecl, five words,
// bare `ret`.
__attribute__((target("mmx"))) void AddNoise_80c664(unsigned char* rows,
                                                    int width,
                                                    unsigned height,
                                                    int pitch, int level) {
    _mm_empty();
    Noise80c664 noise;
    volatile double sigmaSlot =
        static_cast<long double>(0x3f - level) *
            NFS_OBJ(rdata_008C38B0) +
        NFS_OBJ(sharedDoubleOne);
    double offset = NFS_OBJ(sharedDoubleNegative32);
    int filled = 0;
    for (;;) {
        const long double density = ::nfs::CodeAt<Density80c664Fn>(0x007fcabbu)(sigmaSlot, 0.0, offset);
        const int count = ::nfs::math::IntegerConversion::ToInt32(
            density * NFS_OBJ(rdata_008C38A8) +
            NFS_OBJ(sharedDoubleHalf));
        if (count != 0) {
            int step = 0;
            if (count > 0) {
                const unsigned value = static_cast<unsigned char>(
                    ::nfs::math::IntegerConversion::ToInt32(offset));
                ::nfs::FillBlock(noise.levels + filled, value * 0x01010101u,
                                 static_cast<unsigned>(count));
                step = count;
            }
            filled += step;
        }
        const long double next =
            static_cast<long double>(offset) + NFS_OBJ(sharedDoubleOne);
        volatile double offsetSlot = next;
        offset = offsetSlot;
        if (!(next < NFS_OBJ(rdata_008C38A0))) {
            break;
        }
    }
    if (filled < 0x100) {
        ::nfs::FillBlock(noise.levels + filled, 0u,
                         static_cast<unsigned>(0x100 - filled));
    }
    for (unsigned i = 0; i < 0x800; ++i) {
        const unsigned pick = static_cast<unsigned>(
                                  ::nfs::runtime::ThreadRandom::Next()) &
                              0xffu;
        noise.samples[i] = noise.levels[pick];
    }

    const unsigned char first = noise.levels[0];
    const char twice = static_cast<char>(
        static_cast<signed char>(first) * -2);
    const char negated = static_cast<char>(-first);
    const __m64 add = _mm_set1_pi8(twice);
    const __m64 lower = _mm_set1_pi8(negated);
    const __m64 upper = _mm_set1_pi8(negated);

    if (height == 0) {
        return;
    }
    unsigned char* row = rows;
    unsigned remaining = height;
    do {
        const unsigned start = static_cast<unsigned>(
                                   ::nfs::runtime::ThreadRandom::Next()) &
                               0xffu;
        const unsigned char* const source = noise.samples + start;
        int x = 0;
        do {
            __m64 pixels =
                *reinterpret_cast<const Unaligned80c664*>(row + x);
            pixels = _mm_subs_pu8(pixels, lower);
            pixels = _mm_adds_pu8(pixels, add);
            pixels = _mm_subs_pu8(pixels, upper);
            const __m64 grain =
                *reinterpret_cast<const Unaligned80c664*>(source + x);
            pixels = _mm_add_pi8(pixels, grain);
            *reinterpret_cast<Unaligned80c664*>(row + x) = pixels;
            x += 8;
        } while (x < width);
        row += pitch;
    } while (--remaining != 0);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0080c664, nfs::video::AddNoise_80c664);
NFS_DIAGNOSTIC_CODE(0x0080c664, nfs::video::AddNoise_80c664);
