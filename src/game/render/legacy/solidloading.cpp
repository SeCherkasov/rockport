#include "game/file/archives/stream_pack_lifetime.h"
#include "game/file/archives/solid_list_chunk_bindings.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {

int UnloadSolidChunks_507620(unsigned* chunk) {
    return file::SolidListChunkBindings::UnloadList(
        reinterpret_cast<file::SolidListChunk*>(chunk));
}
}  // namespace nfs::render

namespace nfs::render {
// The fixed native adapters answer a full 0/1 word from pack acquisition.
enum class StreamingPackKind { Solid, Texture };

template <StreamingPackKind Kind>
int Load_507700(const char* name, unsigned done, unsigned context, unsigned flags) {
    if constexpr (Kind == StreamingPackKind::Solid)
        return file::StreamPackLifetime::AcquireSolid(name,
            reinterpret_cast<file::StreamRequestDoneFn*>(done), reinterpret_cast<void*>(context), flags);
    else
        return file::StreamPackLifetime::AcquireTexture(name,
            reinterpret_cast<file::StreamRequestDoneFn*>(done), reinterpret_cast<void*>(context), flags);
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00507620, nfs::render::UnloadSolidChunks_507620);
NFS_DIAGNOSTIC_CODE(0x00507620, nfs::render::UnloadSolidChunks_507620);
NFS_BIND_CODE(0x00507700, nfs::render::Load_507700<nfs::render::StreamingPackKind::Solid>);
NFS_DIAGNOSTIC_CODE(0x00507700, nfs::render::Load_507700<nfs::render::StreamingPackKind::Solid>);
NFS_BIND_CODE(0x00507dc0, nfs::render::Load_507700<nfs::render::StreamingPackKind::Texture>);
NFS_DIAGNOSTIC_CODE(0x00507dc0, nfs::render::Load_507700<nfs::render::StreamingPackKind::Texture>);
