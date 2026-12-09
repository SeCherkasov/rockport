#pragma once

#include "core/original.h"

#include "game/file/archives/resource_file.h"

namespace nfs::frontend {

// Coordinates resource requests with the frontend and game-flow managers.
class FrontendResources {
public:
    // 7B40E0 keeps the original ignored ECX context and has no stack words.
    static void NFS_THISCALL ReloadIfPlatformChanged(void* context);
    // Keep flags map to resource-set words60/68/64; each consumes one low byte.
    static void SynchronizeLanguageChunks(char first, char second, char third, char fourth);
    // 662770 services pending resource loads synchronously; no return value.
    static void WaitForPendingLoads();
    static void BeginTransition();
    static void BeginUnloading();
    static void LoadPlatformAfterBundles();
    static void LoadAudioAfterPlatform();
    static void CompleteAudioLoading();
    static void LoadPlatform(file::ResourceFile::Completion* completion, unsigned context);

private:
    class PlatformReload;
};

}  // namespace nfs::frontend
