#include "game/file/archives/stream_pack_lifetime.h"
#include "core/hook.h"

namespace nfs::render {
__attribute__((naked, noinline)) void* NFS_THISCALL Load_506930(
        void*, const char*, unsigned, unsigned, unsigned) {
    asm volatile("jmp %P0" :: "i"(&file::StreamPackLifetime::Acquire) : "memory");
}
}
NFS_BIND_CODE(0x00506930, nfs::render::Load_506930);
NFS_DIAGNOSTIC_CODE(0x00506930, nfs::render::Load_506930);
