#include "game/anim/directory/world_animation_chunks.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
struct WorldAnimationChunkEntries {
    static int LoadDirectory(volatile unsigned& argument) {
        return WorldAnimationChunks::LoadDirectoryArgument(argument);
    }
};

int LoaderWorldAnimInstanceEntry(void* chunk) { return WorldAnimationChunks::LoadInstances(chunk); }
int UnloaderWorldAnimInstanceEntry(void* chunk) { return WorldAnimationChunks::UnloadInstances(chunk); }
int UnloaderWorldAnimEntityData(void* chunk) { return WorldAnimationChunks::UnloadEntities(chunk); }
int UnloaderWorldAnimDirectoryData(void* chunk) { return WorldAnimationChunks::UnloadDirectory(chunk); }

__attribute__((naked)) int LoaderWorldAnimDirectoryData(void*) {
    asm volatile("lea 4(%%esp),%%eax; push %%eax; call %P0; add $4,%%esp; ret"
                 :: "i"(&WorldAnimationChunkEntries::LoadDirectory));
}
}  // namespace nfs::anim

NFS_BIND_CODE(0x0044f080, nfs::anim::LoaderWorldAnimInstanceEntry);
NFS_DIAGNOSTIC_CODE(0x0044f080, nfs::anim::LoaderWorldAnimInstanceEntry);
NFS_BIND_CODE(0x0044f0f0, nfs::anim::UnloaderWorldAnimInstanceEntry);
NFS_DIAGNOSTIC_CODE(0x0044f0f0, nfs::anim::UnloaderWorldAnimInstanceEntry);
NFS_BIND_CODE(0x0044f950, nfs::anim::UnloaderWorldAnimEntityData);
NFS_DIAGNOSTIC_CODE(0x0044f950, nfs::anim::UnloaderWorldAnimEntityData);
NFS_BIND_CODE(0x0044f9d0, nfs::anim::LoaderWorldAnimDirectoryData);
NFS_DIAGNOSTIC_CODE(0x0044f9d0, nfs::anim::LoaderWorldAnimDirectoryData);
NFS_BIND_CODE(0x0044fa70, nfs::anim::UnloaderWorldAnimDirectoryData);
NFS_DIAGNOSTIC_CODE(0x0044fa70, nfs::anim::UnloaderWorldAnimDirectoryData);
