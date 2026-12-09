#include "game/file/bfile_system.h"
#include "game/memory/pools/slotpool_manager.h"
#include "game/thread/system_mutex.h"
#include "core/hook.h"

namespace nfs::file {
memory::SlotPool* BFileSystem::Initialize() {
    auto& slot = *reinterpret_cast<memory::SlotPool* volatile*>(kPool);
    memory::SlotPool* const current = slot;
    if (current != nullptr) return current;
    RequestMutex().Initialize();
    // Native64D8C9..E6 does not recheck the slot after mutex initialization.
    // Publish even a null result, returning the same held allocation pointer.
    memory::SlotPool* const pool = memory::SlotPoolManager::Current().Create(
        0x40u, 0x44u, NFS_AT(rdata_008A8A80), 0u);
    slot = pool;
    return pool;
}
}  // namespace nfs::file

NFS_BIND_CODE(0x0064d8c0, nfs::file::BFileSystem::Initialize);
NFS_DIAGNOSTIC_CODE(0x0064d8c0, nfs::file::BFileSystem::Initialize);
