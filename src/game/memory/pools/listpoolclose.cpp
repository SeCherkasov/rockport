#include "game/file/archives/archive_resource_storage.h"
#include "core/hook.h"
#include "game/memory/pools/slotpool_manager.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

// Closing the node pool held at 0x00915FB0 (the pool the pooled lists of
// stl/listclear.cpp and msvc/releasenamed.cpp return their nodes to).
// Belongs next to memory/pools/slotpool_manager.cpp.

namespace nfs::memory {
namespace {

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

}  // namespace

// 0x004FB1F0, 13 bytes. Deletes the pool held at 0x00915FB0 through
// 0x00466330 (the global is not cleared) and leaves that answer in eax.
// No call site in the image. Cdecl, no words, bare `ret`.
void* CloseListPool_4fb1f0() {
    return reinterpret_cast<void*>(
        ::nfs::memory::SlotPoolManager::DestroyCurrentNative(Global<void*>(::nfs::file::kStreamingPackPool.Address())));
}

}  // namespace nfs::memory

NFS_BIND_CODE(0x004fb1f0, nfs::memory::CloseListPool_4fb1f0);
NFS_DIAGNOSTIC_CODE(0x004fb1f0, nfs::memory::CloseListPool_4fb1f0);
