#include "game/file/bfile_system.h"
#include "game/file/cache/bfile_cache.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/thread/system_mutex.h"
#include "game/thread/timers.h"
#include "core/hook.h"

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);

void BFileSystem::Shutdown() {
    auto& pool = *reinterpret_cast<memory::SlotPool* volatile*>(kPool);
    if (pool == nullptr) return;
    auto& pending = *static_cast<volatile int*>(kPendingTotal);
    for (;;) {
        if (pending != 0) {
            thread::ServiceTimers();
            ServiceCompletions();
        }
        // Native661233 reloads after both callbacks, before deciding to yield.
        if (pending == 0) break;
        THREAD_yield(8u);
    }
    BFileCache::EvictUnused();
    // Native661257 reads the CURRENT pool after eviction, then clears only
    // after destruction returns. Neither wait nor eviction holds this pointer.
    memory::SlotPoolManager::Current().Destroy(pool);
    pool = nullptr;
    RequestMutex().Destroy();
}
}  // namespace nfs::file

NFS_BIND_CODE(0x00661210, nfs::file::BFileSystem::Shutdown);
NFS_DIAGNOSTIC_CODE(0x00661210, nfs::file::BFileSystem::Shutdown);
