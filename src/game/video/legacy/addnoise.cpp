#include "core/original_data/shared/angular_and_sample_constants.h"
#include "core/original_data/shared/shared_numeric_constants.h"
#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "game/runtime/thread_random.h"
#include "game/math/scalar/integer_conversion.h"
#include <emmintrin.h>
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



// The SSE2 twin of the plane noise of the movie player; the plain one is
// AddNoise_7fcaea in net/addnoise.cpp.

namespace nfs::video {

namespace {

template <typename T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x007FCABB -- the normal density (sigma, mean, x), cdecl, three doubles;
// it ends in `fdivp; ret` and answers wide.
using Density81271fFn = long double(double sigma, double mean, double x);
// 0x007CBF90 -- the CRT's rand(), cdecl, no words.

// The frame of the original: 0x800 drawn samples at [ebp-0x980], the
// table of offsets right after them at [ebp-0x180], 0x130 bytes up to the
// constant vectors at [ebp-0x50]. The rows read up to 15 bytes past the
// run they start from; keeping the two arrays adjacent keeps those reads
// where the original's go.
struct Noise81271f {
    unsigned char samples[0x800];
    unsigned char levels[0x130];
};

}  // namespace

// 0x0081271F, 479 bytes. Adds noise to an 8-bit plane, 16 bytes at a
// time with SSE2. `emms` first. The table and the samples are built as in
// 0x007FCAEA: offsets -32..31 (0x0089EB88, step 1.0 at 0x008942E8, up to
// 32.0 at 0x008C38A0), each repeated density * 256 (0x008C38A8) + 0.5
// (0x008987A8) times through _ftol, with sigma (63 - level) * 0x008C38B0
// + 1.0 rounded to double (`fstp QWORD` at 0x0081275B), zero-padded to
// 256; 0x800 samples drawn with rand() & 0xFF.
//
// Blocks. 0x008127DF..0x008127F6: the next offset is stored rounded
// (`fst QWORD`), the test `test ah,0x5` + `jnp` back runs on the unrounded
// sum: loop while sum < 32, unordered leaves. 0x00812843..0x0081288B: with
// t = the first table byte, three 16-byte constants: [ebp-0x50] = the low
// byte of t * -2 (`imul dl`, signed), [ebp-0x40] and [ebp-0x30] = -t.
// 0x0081289C..0x008128F3: per row (height unsigned, none at zero) a random
// start in the samples, then 16 bytes a turn, the first one unconditional
// (`cmp eax,ecx; jl` at the end, signed): x = p -sat [ebp-0x40], +sat
// [ebp-0x50], -sat [ebp-0x30] (unsigned saturation), then + noise with
// wrap (`paddb`), unaligned loads and stores. The row pointer steps by the
// pitch. No caller in the image. cdecl, five words, bare `ret`.
__attribute__((target("mmx,sse,sse2"))) void AddNoise_81271f(
    unsigned char* rows, int width, unsigned height, int pitch, int level) {
    _mm_empty();
    Noise81271f noise;
    volatile double sigmaSlot =
        static_cast<long double>(0x3f - level) *
            NFS_OBJ(rdata_008C38B0) +
        NFS_OBJ(sharedDoubleOne);
    double offset = NFS_OBJ(sharedDoubleNegative32);
    int filled = 0;
    for (;;) {
        const long double density = ::nfs::CodeAt<Density81271fFn>(0x007fcabbu)(sigmaSlot, 0.0, offset);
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
    const __m128i add = _mm_set1_epi8(twice);
    const __m128i lower = _mm_set1_epi8(negated);
    const __m128i upper = _mm_set1_epi8(negated);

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
            __m128i pixels = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(row + x));
            pixels = _mm_subs_epu8(pixels, lower);
            pixels = _mm_adds_epu8(pixels, add);
            pixels = _mm_subs_epu8(pixels, upper);
            const __m128i grain = _mm_loadu_si128(
                reinterpret_cast<const __m128i*>(source + x));
            pixels = _mm_add_epi8(pixels, grain);
            _mm_storeu_si128(reinterpret_cast<__m128i*>(row + x), pixels);
            x += 0x10;
        } while (x < width);
        row += pitch;
    } while (--remaining != 0);
}

}  // namespace nfs::video

NFS_BIND_CODE(0x0081271f, nfs::video::AddNoise_81271f);
NFS_DIAGNOSTIC_CODE(0x0081271f, nfs::video::AddNoise_81271f);
