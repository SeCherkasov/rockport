#include "core/hook.h"
#include "core/original.h"
#include "game/render/original_data/objects.h"
#include "game/render/scene/sky_track_textures.h"

namespace nfs::render {

unsigned ReadSkyTrackTextureWord(unsigned index) {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    return reinterpret_cast<const unsigned*>(NFS_AT(bss_009829F0))[index];
#else
    if (index >= skyTrackTextureCount) return 0;
    return reinterpret_cast<unsigned>(skyTrackTextureSlots.textures[index]);
#endif
}

}  // namespace nfs::render

NFS_BIND_CODE(0x006c0d40, nfs::render::ReadSkyTrackTextureWord);
NFS_DIAGNOSTIC_CODE(0x006c0d40, nfs::render::ReadSkyTrackTextureWord);
