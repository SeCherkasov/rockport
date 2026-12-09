#include "core/field.h"
#include "game/render/textures/texture_images.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"
#include "game/memory/allocation/heap.h"
#include "game/string/string.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
}  // namespace nfs::render



// DumpPreComp, zWorld.obj.

namespace nfs::sweep12 {
unsigned NFS_THISCALL GetFieldAt0x74_bedc0(void* self, unsigned unused);
}  // namespace nfs::sweep12

namespace nfs::sweep41 {

namespace {

template <class T>
T& At(void* self, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(self) + offset);
}

template <class T>
const T& At(const void* self, unsigned offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const unsigned char*>(self) + offset);
}

// The whole words first and the odd tail after, which is how the original
// splits every one of its byte copies.
void CopyBytesSplit(void* destination, const void* source, unsigned bytes) {
    unsigned words = bytes >> 2;
    __asm__ __volatile__("rep movsl"
                         : "+D"(destination), "+S"(source), "+c"(words)
                         :
                         : "memory");
    unsigned rest = bytes & 3u;
    __asm__ __volatile__("rep movsb"
                         : "+D"(destination), "+S"(source), "+c"(rest)
                         :
                         : "memory");
}

}  // namespace


// 0x0073B360, cdecl, two arguments. A skin copied straight into a texture:
// the pixels first, and the palette after it when the surface is an
// eight-bit one.
//
// The width of a pixel is decided by the same field the previous body reads:
// four bytes at 0x20, one otherwise. The copy is split into whole words and
// an odd tail, and is written as the `rep` pair the original uses -- at -O3 a
// loop here would become a call to memcpy, and the original makes no call
// there.
//
// 0x006BEDC0 is ours as well -- sweep12 replaced it -- so it too goes by
// name. Reaching it with `OriginalAt` would land back in our own module
// rather than in the original, which is what `make abi` looks for.
int DumpPreComp(void* source, void* texture) {
    void* const pixels =
        ::nfs::render::TextureImages::Lock(
            *static_cast<::nfs::render::TextureImageTarget*>(texture));

    const int depth = At<unsigned char>(texture, 0x4a) == 0x20 ? 4 : 1;
    const int height = At<short>(texture, 0x46);
    const int width = At<short>(texture, 0x44);
    CopyBytesSplit(pixels, At<const void*>(source, 0x0c),
                   static_cast<unsigned>(depth * height * width));

    if (At<unsigned char>(texture, 0x4a) == 8) {
        void* const palette = reinterpret_cast<void*>(
            ::nfs::sweep12::GetFieldAt0x74_bedc0(texture, 1));

        CopyBytesSplit(palette, At<const void*>(source, 0x10),
                       static_cast<unsigned>(At<int>(source, 0x1c)) * 4u);
    }

    ::nfs::render::TextureImages::Unlock(*static_cast<::nfs::render::TextureImageTarget*>(texture));
    return 1;
}

}  // namespace nfs::sweep41

NFS_BIND_CODE(0x0073b360, nfs::sweep41::DumpPreComp);
NFS_DIAGNOSTIC_CODE(0x0073b360, nfs::sweep41::DumpPreComp);
