#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::render {
void* GetTextureInfo_503400(unsigned key, int warn, int unloaded);
}  // namespace nfs::render



// UpdateLightTextures, zEcstasy.obj.

namespace nfs::render {
// 0x00503400, GetTextureInfo: cdecl (key, warn, unloaded).
using TextureInfo505350Fn = void*(unsigned key, int warn, int unloaded);

// 0x00505350, 38 bytes. eLightUpdateTextures: looks up the three light
// textures keyed by the words at 0x008F2434 and stores their infos at
// 0x00915114. Cdecl, bare `ret`.
void UpdateLightTextures_505350() {
    for (unsigned step = 0; step < 0xcu; step += 4) {
        // The offset goes through a barrier so that neither base is folded
        // into the other nor into a loop bound the original never names.
        const unsigned offset = ::nfs::Opaque(step);
        const unsigned key =
            *reinterpret_cast<const unsigned*>(NFS_AT(data_008F2434) + offset);
        void* const info =
            ::nfs::Named<TextureInfo505350Fn>(&::nfs::render::GetTextureInfo_503400)(key, 0, 0);
        *reinterpret_cast<void**>(NFS_AT(bss_00915114) + offset) = info;
    }
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00505350, nfs::render::UpdateLightTextures_505350);
NFS_DIAGNOSTIC_CODE(0x00505350, nfs::render::UpdateLightTextures_505350);
