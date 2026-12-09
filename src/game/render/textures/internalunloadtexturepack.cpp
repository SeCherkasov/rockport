#include "game/file/archives/texture_pack_header_bindings.h"
#include "core/hook.h"

namespace nfs::render {

// The named entry reuses this same incoming cell for the scan end.
void __attribute__((naked, noinline)) InternalUnloadTexturePackHeaderChunks(void*) {
    asm volatile("jmp %P0" :: "i"(&file::TexturePackHeaderBindings::Unload));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x00507a80, nfs::render::InternalUnloadTexturePackHeaderChunks);
NFS_DIAGNOSTIC_CODE(0x00507a80, nfs::render::InternalUnloadTexturePackHeaderChunks);
