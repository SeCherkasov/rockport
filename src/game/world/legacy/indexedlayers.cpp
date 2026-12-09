#include "core/field.h"
#include "game/render/textures/texture_images.h"
#include "core/hook.h"
#include "core/original.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::world {
}  // namespace nfs::world



// A nineteenth slice of the 0x0065A470..0x007661D0 band; the file header of
// band65a470.cpp describes the band.
//
// One body: 0x0073B470, which builds a sixteen-step fade palette and then
// composites two indexed pictures into a third.

namespace nfs::world {
namespace {

template <class T>
const T& At(const void* base, unsigned offset) {
    return *reinterpret_cast<const T*>(static_cast<const unsigned char*>(base) +
                                       offset);
}

// 0x006BEDC0 answers the palette at +0x74, ignoring its stack selector.
using LockPaletteFn = unsigned* NFS_THISCALL(void* picture, int which);

// 0x0073AD90. Answers the recoloured form of one colour under the fourth
// argument of this function.
using RecolourFn = unsigned(unsigned colour, int style);

// 0x0073AE60. Mixes `count` colours by `count` weights; the last argument is
// zero here. Answers the mix.
using MixFn = unsigned(const unsigned* colours, const float* weights,
                       int count, int flags);

}  // namespace

// 0x0073B470. Always answers one.
//
// The destination's palette is filled in sixteen rows of sixteen. Row j mixes
// each of the source palette's first sixteen entries with its recoloured self,
// by weights (1 - j/15, j/15) -- 0.0666666701 is the constant at 0x008A7DDC,
// and the two weights are stored in that order because the original leaves
// 1 - j/15 on top of the register stack. Only the low twenty-four bits of the
// mix are kept: the top byte comes back from the source entry through the
// `xor`/`and`/`xor` the original uses instead of a mask and an or.
//
// So the destination palette is a sixteen-step fade of the source palette
// toward its recoloured self, and the index into it is a high nibble picking
// the step and a low byte picking the entry.
//
// The pixels are then combined over the destination's own width times height,
// read as two signed words at +0x44 and +0x46 of the destination picture. For
// each byte: the mask picture's byte selects an entry of the mask's palette,
// bits 4 through 7 of that entry become the high nibble, and the source
// picture's byte is added to it as a byte -- added, not or'ed, so a source
// byte above fifteen carries into the nibble. That is the original's
// arithmetic and it is reproduced as it stands.
//
// Nothing is written when the destination is empty: the loop is a `jae` over
// unsigned pointers, so a zero count writes nothing at all.
int BlendIndexedLayers_73b470(void* destination, void* source, void* mask,
                              int style) {
    unsigned char* const destinationPixels =
        static_cast<unsigned char*>(::nfs::render::TextureImages::Lock(
            *static_cast<::nfs::render::TextureImageTarget*>(destination)));
    unsigned* const destinationPalette =
        ::nfs::CodeAt<LockPaletteFn>(0x006bedc0u)(destination, 1);

    unsigned char* const sourcePixels =
        static_cast<unsigned char*>(::nfs::render::TextureImages::Lock(
            *static_cast<::nfs::render::TextureImageTarget*>(source)));
    unsigned* const sourcePalette =
        ::nfs::CodeAt<LockPaletteFn>(0x006bedc0u)(source, 0);

    unsigned char* const maskPixels = static_cast<unsigned char*>(::nfs::render::TextureImages::Lock(
        *static_cast<::nfs::render::TextureImageTarget*>(mask)));
    unsigned* const maskPalette = ::nfs::CodeAt<LockPaletteFn>(0x006bedc0u)(mask, 0);

    unsigned* entry = destinationPalette;
    for (int step = 0; step < 0x10; ++step) {
        const long double scaled =
            static_cast<long double>(step) * 0.06666667014360428f;

        float weights[2];
        weights[0] = static_cast<float>(1.0f - scaled);
        weights[1] = static_cast<float>(scaled);

        for (int index = 0; index < 0x10; ++index) {
            unsigned colours[2];
            colours[0] = sourcePalette[index];
            colours[1] = ::nfs::CodeAt<RecolourFn>(0x0073ad90u)(colours[0], style);

            const unsigned mixed = ::nfs::CodeAt<MixFn>(0x0073ae60u)(colours, weights,
                                                              2, 0);
            *entry = ((mixed ^ colours[0]) & 0xffffffu) ^ colours[0];
            ++entry;
        }
    }

    const unsigned count =
        static_cast<unsigned>(At<short>(destination, 0x44u) *
                              At<short>(destination, 0x46u));
    unsigned char* const end = destinationPixels + count;

    for (unsigned char* out = destinationPixels; out < end; ++out) {
        const unsigned offset =
            static_cast<unsigned>(out - destinationPixels);
        const unsigned step = maskPalette[maskPixels[offset]];
        const unsigned char high =
            static_cast<unsigned char>(((step >> 4) & 0xfu) << 4);
        *out = static_cast<unsigned char>(high + sourcePixels[offset]);
    }

    ::nfs::render::TextureImages::Unlock(*static_cast<::nfs::render::TextureImageTarget*>(mask));
    ::nfs::render::TextureImages::Unlock(*static_cast<::nfs::render::TextureImageTarget*>(source));
    ::nfs::render::TextureImages::Unlock(*static_cast<::nfs::render::TextureImageTarget*>(destination));

    return 1;
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0073b470, nfs::world::BlendIndexedLayers_73b470);
NFS_DIAGNOSTIC_CODE(0x0073b470, nfs::world::BlendIndexedLayers_73b470);
