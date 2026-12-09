#include "game/file/archives/texture_pack_header_bindings.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::render {

// The named entry borrows this same incoming argument cell for allocation/EH.
void* __attribute__((naked, noinline)) LoadHeaderChunks_5078e0(void*) {
    asm volatile("jmp %P0" :: "i"(&file::TexturePackHeaderBindings::Load));
}

}  // namespace nfs::render

NFS_BIND_CODE(0x005078e0, nfs::render::LoadHeaderChunks_5078e0);
NFS_DIAGNOSTIC_CODE(0x005078e0, nfs::render::LoadHeaderChunks_5078e0);
