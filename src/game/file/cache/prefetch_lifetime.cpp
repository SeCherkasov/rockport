#include "game/file/cache/prefetch_worker.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"

namespace nfs::file {
int PrefetchWorker::RegisterQueueCleanup() {
    return runtime::ExitRegistry::RegisterCallback(&ClearQueuedFiles) != nullptr ? 0 : -1;
}

void PrefetchWorker::ClearQueuedFiles() {
    Current().queued.Clear();
}
} // namespace nfs::file

NFS_BIND_CODE(0x0088db05, nfs::file::PrefetchWorker::RegisterQueueCleanup);
NFS_DIAGNOSTIC_CODE(0x0088db05, nfs::file::PrefetchWorker::RegisterQueueCleanup);
NFS_BIND_CODE(0x0088f145, nfs::file::PrefetchWorker::ClearQueuedFiles);
NFS_DIAGNOSTIC_CODE(0x0088f145, nfs::file::PrefetchWorker::ClearQueuedFiles);
