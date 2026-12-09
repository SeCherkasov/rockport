#include "game/thread/system_mutex.h"
#include "game/memory/pools/platform_block_transfers.h"
#include "platform/threads.h"

namespace nfs::thread {
void* NFS_THISCALL SystemMutex::ClearStorage(void* storage) {
    memory::PlatformBlockTransfers::Clear(storage, sizeof(SystemMutex));
    return storage;
}

void SystemMutex::Initialize() { platform::InitializeCriticalSection(&section); }
void SystemMutex::Destroy() { platform::DeleteCriticalSection(&section); }
void SystemMutex::Lock() { platform::EnterCriticalSection(&section); }
void SystemMutex::Unlock() { platform::LeaveCriticalSection(&section); }
}
