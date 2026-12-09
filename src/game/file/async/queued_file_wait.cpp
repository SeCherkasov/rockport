#include "game/file/async/queued_file_service.h"
#include "game/file/file_storage.h"
#include "core/original_data/shared/objects.h"

#include "core/hook.h"
#include "core/original.h"

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);

__attribute__((noipa, force_align_arg_pointer))
unsigned QueuedFileService::BlockUntilLoaded(unsigned waitWord) {
    if (waitWord == 0u) return 0u;
    auto& running = *reinterpret_cast<volatile int*>(NFS_AT_INT(bss_0092590C));
    auto* const sentinel = reinterpret_cast<QueuedFile*>(PendingQueuedFileRing());
    auto& first = static_cast<volatile QueuedFileLink*>(PendingQueuedFileRing())->next;
    while (running != 0 || first != sentinel) {
        THREAD_yield(8u);
        CheckCallbacks();
        StartLoads();
    }
    // Native exits with the zero running count still in full EAX.
    return 0u;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x006627a0, nfs::file::QueuedFileService::BlockUntilLoaded);
NFS_DIAGNOSTIC_CODE(0x006627a0, nfs::file::QueuedFileService::BlockUntilLoaded);
