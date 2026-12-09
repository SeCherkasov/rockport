#include "game/file/async/queued_file_service.h"
#include "core/hook.h"
#include "core/original.h"




// ServiceQueuedFiles as the sound bank loaders and unloaders call it
// (0x004D09A0, 0x004D0A60, 0x004D1460, 0x004D17E0).

namespace nfs::audio {

// 0x00661C70, 10 bytes. Finished queued files get their callbacks
// (0x00660D90, cdecl), then the next queued loads start (0x00661AA0,
// cdecl; tail jump). Cdecl, no arguments.

void ServiceQueuedFiles_661c70() {
    ::nfs::file::QueuedFileService::CheckCallbacks();
    ::nfs::file::QueuedFileService::StartLoads();
}

}  // namespace nfs::audio

NFS_BIND_CODE(0x00661c70, nfs::audio::ServiceQueuedFiles_661c70);
NFS_DIAGNOSTIC_CODE(0x00661c70, nfs::audio::ServiceQueuedFiles_661c70);
