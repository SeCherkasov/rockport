#include "game/file/archives/texture_pack_chunk_loader.h"
#include "core/hook.h"

namespace nfs::file {

struct TexturePackChunkLoaderEntries {
    static int __attribute__((used, noinline)) Load(TexturePackLoadArguments* arguments) {
        return TexturePackChunkLoader::LoadBorrowed(*arguments);
    }
};

// 0x00507B50: retain the original incoming cell reused by the animation arm.
int __attribute__((naked, noinline)) LoaderTexturePack(void*) {
    asm volatile("lea 4(%%esp),%%eax\n\tpush %%eax\n\t"
                 "call %P0\n\tlea 4(%%esp),%%esp\n\tret"
                 :: "i"(&TexturePackChunkLoaderEntries::Load));
}

}  // namespace nfs::file

NFS_BIND_CODE(0x00507b50, nfs::file::LoaderTexturePack);
NFS_DIAGNOSTIC_CODE(0x00507b50, nfs::file::LoaderTexturePack);
