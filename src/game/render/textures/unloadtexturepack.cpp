#include "game/file/archives/texture_pack_chunk_loader.h"
#include "core/hook.h"

namespace nfs::render {

int UnloadTexturePack_507d10(void* chunk) {
    return file::TexturePackChunkLoader::Unload(
        static_cast<file::TexturePackChunkPrefix*>(chunk));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00507d10, nfs::render::UnloadTexturePack_507d10);
NFS_DIAGNOSTIC_CODE(0x00507d10, nfs::render::UnloadTexturePack_507d10);
