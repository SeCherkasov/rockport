#include "game/file/cache/prefetch_worker.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"

namespace nfs::file {
void* Initialise_88dafb() {
    return thread::SystemMutex::ClearStorage(&PrefetchWorker::Current().lock);
}

} // namespace nfs::file

NFS_BIND_CODE(0x0088dafb, nfs::file::Initialise_88dafb);
NFS_DIAGNOSTIC_CODE(0x0088dafb, nfs::file::Initialise_88dafb);
