#include "game/anim/directory/resource_directory.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::anim {
void* PublishDirectoryTable(void* chunk) {
    return AnimationResources::PublishTable(AnimationResources::Table::Chunk37070, chunk);
}
void* PublishSecondaryDirectoryTable(void* chunk) {
    return AnimationResources::PublishTable(AnimationResources::Table::Chunk37060, chunk);
}
int LoaderAnimDirectoryData(void* chunk) { return AnimationResources::LoadDirectory(chunk); }
int UnloaderAnimDirectoryData(void* chunk) { return AnimationResources::UnloadDirectory(chunk); }
void CAnimEngineManager_Init() { AnimationResources::InitializeEngine(); }
}  // namespace nfs::anim

NFS_BIND_CODE(0x00449770, nfs::anim::PublishDirectoryTable);
NFS_DIAGNOSTIC_CODE(0x00449770, nfs::anim::PublishDirectoryTable);
NFS_BIND_CODE(0x00449790, nfs::anim::PublishSecondaryDirectoryTable);
NFS_DIAGNOSTIC_CODE(0x00449790, nfs::anim::PublishSecondaryDirectoryTable);
NFS_BIND_CODE(0x004497b0, nfs::anim::LoaderAnimDirectoryData);
NFS_DIAGNOSTIC_CODE(0x004497b0, nfs::anim::LoaderAnimDirectoryData);
NFS_BIND_CODE(0x00449810, nfs::anim::UnloaderAnimDirectoryData);
NFS_DIAGNOSTIC_CODE(0x00449810, nfs::anim::UnloaderAnimDirectoryData);
NFS_BIND_CODE(0x00449870, nfs::anim::CAnimEngineManager_Init);
NFS_DIAGNOSTIC_CODE(0x00449870, nfs::anim::CAnimEngineManager_Init);
