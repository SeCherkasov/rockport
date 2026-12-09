#include "game/render/resources/scene_resource_chunks.h"
#include "core/hook.h"

namespace nfs::render {
int ParseResourceChunk_501a10(void* chunk) {
    return SceneResourceChunks::Load(chunk);
}
}
namespace nfs::file {
int UnloaderLights(void* chunk) {
    return render::SceneResourceChunks::Unload(chunk);
}
}
NFS_BIND_CODE(0x00501a10, nfs::render::ParseResourceChunk_501a10);
NFS_DIAGNOSTIC_CODE(0x00501a10, nfs::render::ParseResourceChunk_501a10);
NFS_BIND_CODE(0x00501bf0, nfs::file::UnloaderLights);
NFS_DIAGNOSTIC_CODE(0x00501bf0, nfs::file::UnloaderLights);
