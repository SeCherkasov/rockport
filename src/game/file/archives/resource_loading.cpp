#include "game/file/async/queued_file_service.h"
#include "core/original_data/dead/objects.h"
#include "game/file/archives/resource_file.h"
#include "game/memory/pools/slotpool.h"
#include "game/file/async/deferred_callback_queue.h"
#include "game/file/file_storage.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/file/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
void* OpenNamedPool_4662e0(unsigned size, unsigned count, const char* name, unsigned flags);
}

namespace nfs::file {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
}

memory::SlotPool*& ResourceLoading::FilePoolSlot() {
    return *reinterpret_cast<memory::SlotPool**>(NFS_AT(bss_00925878));
}

memory::SlotPool* ResourceLoading::FilePool() {
    return FilePoolSlot();
}

memory::SlotPool* ResourceLoading::InitializeFilePool() {
    // ResourceFile's complete binary record is one pool slot. The original
    // startup path replaces the slot without testing or releasing its old pool.
    auto* const pool = static_cast<memory::SlotPool*>(memory::OpenNamedPool_4662e0(
        sizeof(ResourceFile), 0x50u,
        reinterpret_cast<const char*>(NFS_AT_INT(rdata_008A892C)), 0u));
    FilePoolSlot() = pool;
    return pool;
}

// Deferred completions precede queued reads. At most one unfinished resource
// is completed per call; its callback may change the list and global counts.

int ResourceLoading::Service() {
    DeferredFileCallbackQueue::Drain();
    ::nfs::file::QueuedFileService::CheckCallbacks();
    ::nfs::file::QueuedFileService::StartLoads();
    if (PendingResourceCount() == 0) {
        return 0;
    }
    ListNode* const sentinel = ResourceFileRing();
    for (auto* file = reinterpret_cast<ResourceFile*>(sentinel->next);
         reinterpret_cast<ListNode*>(file) != sentinel;
         file = reinterpret_cast<ResourceFile*>(file->link.next)) {
        if (file->loaded != 0) {
            continue;
        }
        file->FinishLoading();
        if (file->loaded != 0) {
            --PendingResourceCount();
            DeferredFileCallback* const done = file->completion;
            if (done != nullptr) {
                done(file->completion_context);
            }
        }
        return PendingResourceCount();
    }
    return 0;
}


int Service_6626b0() { return ResourceLoading::Service(); }
}  // namespace nfs::file
NFS_BIND_CODE(0x006626b0, nfs::file::Service_6626b0);
NFS_DIAGNOSTIC_CODE(0x006626b0, nfs::file::Service_6626b0);

NFS_BIND_CODE(0x0064aba0, nfs::file::ResourceLoading::InitializeFilePool);
NFS_DIAGNOSTIC_CODE(0x0064aba0, nfs::file::ResourceLoading::InitializeFilePool);
