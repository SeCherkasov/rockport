#include "core/original_data/shared/shared_numeric_constants.h"
#include "game/render/textures/texture_images.h"
#include "core/hook.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
unsigned ScaleColours(unsigned first, unsigned second);
}  // namespace nfs::world



// CompositeWheel32, zWorld.obj.

// 0x0073B640 -- one pass over three locked dword buffers, reached only from
// 0x00749A00.
//
// The three arguments 0, 1 and 2 are the objects the buffers belong to; each
// is locked through 0x006BED80 (`ret 0x4`, the object in ecx, a flag on the
// stack -- 1 for the first, 0 for the other two) and let go again through
// 0x006BEDB0 in the reverse order. The fourth argument is a colour, and the
// first thing the body does with it is move its bytes about:
// `shr`/`mov dh,cl`/`mov dl,al`/`shl edx,8` twice builds
// (b3<<24)|(b0<<16)|(b1<<8)|b2 -- alpha and the second byte stay where they
// are and the outer two change places -- and writes it back over the incoming
// argument slot at 0x0073B676.
//
// The walk is over the product of the two signed sixteen-bit fields at +0x44
// and +0x46 of the first argument, in dwords (`lea ebx,[ebp+ecx*4]`), and per
// element it does three things:
//
//   * copies the second buffer's element into the first;
//   * blends that element with the byte-swapped colour through 0x0073AD90 and
//     writes the answer over it;
//   * mixes the two of them through 0x0073AE60 with the weights (1-t, t),
//     where t is the second byte of the third buffer's element over 255, and
//     keeps only the low three bytes of that mix -- the top byte comes from
//     the second buffer's element (`xor eax,edi; and eax,0xffffff; xor
//     eax,edi`).
//
// Both callees are cdecl: the six pushes of one turn are taken back in one
// `add esp,0x18` at 0x0073B74A, which only adds up if neither cleaned its own.
//
// The one rounding the original does inside the loop is `fstp DWORD PTR
// [esp+0x14]` at 0x0073B6FF, and the value is read back twice afterwards --
// once by `fsub` for the first weight and once as a raw word for the second.
// A plain `const float` will not round at -O3, so the slot is written out.
//
// The `test ecx,ecx; jge` around the 2^32 cell at 0x00891214 is the unsigned
// fixup MSVC emits for every `fild`; here the value came out of `movzx` from
// a byte and the `fadd` is unreachable, which is why nothing stands for it.

namespace nfs::math {
namespace {

template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

// 0x0073AD90 -- bare `ret`, two stack arguments, the answer in eax.
using BlendPairFn = unsigned(unsigned first, unsigned second);

// 0x0073AE60 -- bare `ret`, four stack arguments; the third is the count the
// body compares against zero at 0x0073AE6F, and it is 2 at this site.
using MixFn = unsigned(const unsigned* colours, const float* weights,
                       int count, int flags);

}  // namespace

// 0x0073B640, 330 bytes. cdecl, bare `ret`, four stack arguments; the answer
// is the constant one (`mov eax,0x1` at 0x0073B780).
int CompositeWheel32(void* first, void* second, void* third, unsigned colour) {
    const unsigned swapped = (colour & 0xff000000u) |
                             ((colour & 0x000000ffu) << 16) |
                             (colour & 0x0000ff00u) |
                             ((colour >> 16) & 0x000000ffu);

    unsigned* const destination = static_cast<unsigned*>(::nfs::render::TextureImages::Lock(
        *static_cast<::nfs::render::TextureImageTarget*>(first)));
    unsigned* const source = static_cast<unsigned*>(::nfs::render::TextureImages::Lock(
        *static_cast<::nfs::render::TextureImageTarget*>(second)));
    unsigned* const weightsBuffer =
        static_cast<unsigned*>(::nfs::render::TextureImages::Lock(
            *static_cast<::nfs::render::TextureImageTarget*>(third)));

    const int count = static_cast<int>(At<short>(first, 0x46u)) *
                      static_cast<int>(At<short>(first, 0x44u));
    unsigned* const end = destination + count;

    for (unsigned* cursor = destination; cursor < end; ++cursor) {
        const unsigned offset = static_cast<unsigned>(cursor - destination);
        const unsigned taken = source[offset];
        const unsigned char alpha =
            reinterpret_cast<const unsigned char*>(weightsBuffer + offset)[1];
        // 0x73B6D9 reads the mask before the aliased destination store.
        *cursor = taken;
        const long double wide = static_cast<long double>(alpha) *
                                Global<const float>(NFS_AT(sharedUnsignedByteNormalizationScale));
        volatile float slot = static_cast<float>(wide);
        const float fraction = slot;

        const unsigned blended =
            ::nfs::Named<BlendPairFn>(&::nfs::world::ScaleColours)(taken, swapped);
        *cursor = blended;

        const float weights[2] = {Global<const float>(NFS_AT(sharedUnitAndBaseInterface)) - fraction,
                                  fraction};
        const unsigned colours[2] = {taken, blended};
        const unsigned mixed =
            ::nfs::CodeAt<MixFn>(0x0073ae60u)(colours, weights, 2, 0);
        *cursor = ((mixed ^ taken) & 0x00ffffffu) ^ taken;
    }

    ::nfs::render::TextureImages::Unlock(*static_cast<::nfs::render::TextureImageTarget*>(third));
    ::nfs::render::TextureImages::Unlock(*static_cast<::nfs::render::TextureImageTarget*>(second));
    ::nfs::render::TextureImages::Unlock(*static_cast<::nfs::render::TextureImageTarget*>(first));
    return 1;
}

}  // namespace nfs::math

NFS_BIND_CODE(0x0073b640, nfs::math::CompositeWheel32);
NFS_DIAGNOSTIC_CODE(0x0073b640, nfs::math::CompositeWheel32);
