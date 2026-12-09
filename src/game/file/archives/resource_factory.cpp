#include "game/file/archives/resource_file.h"
#include "game/file/file_storage.h"
#include "game/memory/pools/slotpool.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"
#include <cstdlib>

namespace nfs::file {
namespace {
memory::SlotPool* Pool() {
    return ResourceLoading::FilePool();
}
ListNode* Files() {
    return ResourceFileRing();
}
struct Creation {
    void* storage;
    const char* path;
    unsigned kind;
    unsigned flags;
    unsigned offset;
    unsigned size;
    volatile bool complete = false;
};
void ConstructAndPublish(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    ResourceFile* const file = ResourceFile::Construct(
        creation.storage, creation.path, creation.kind, creation.flags,
        creation.offset, creation.size);
    ListNode* const head = Files();
    ListNode* const tail = head->prev;
    tail->next = &file->link;
    head->prev = &file->link;
    file->link.prev = tail;
    file->link.next = head;
    __asm__ volatile("" : : : "memory");
    creation.complete = true;
}
void ReleaseFailedCreation(void* payload) {
    auto& creation = *static_cast<Creation*>(payload);
    // 87a150 -> 64a420 returns only the raw slot to the current pool.
    if (!creation.complete) Pool()->ReleaseObject(creation.storage);
}
}

ResourceFile* ResourceFile::Create(const char* path, unsigned kind,
                                    unsigned flags, unsigned offset, unsigned size) {
    void* const storage = Pool()->Allocate();
    // Keep the existing allocation-failure policy: no null list publication.
    if (storage == nullptr) std::abort();
    Creation creation{storage, path, kind, flags, offset, size};
    platform::RunWithRuntimeCleanup(ConstructAndPublish, ReleaseFailedCreation, &creation);
    return static_cast<ResourceFile*>(storage);
}

void* Create_65fd30(const char* name, unsigned kind, unsigned flags,
                    unsigned offset, unsigned size) {
    return ResourceFile::Create(name, kind, flags, offset, size);
}
void* CreateAndBind_662670(const char* path, unsigned kind, int flags,
                           unsigned callback, unsigned context, int offset, int size) {
    ResourceFile* const file = ResourceFile::Create(path, kind,
        static_cast<unsigned>(flags), static_cast<unsigned>(offset), static_cast<unsigned>(size));
    file->BeginLoad(reinterpret_cast<ResourceFile::Completion*>(callback), context);
    return file;
}
}  // namespace nfs::file
NFS_BIND_CODE(0x0065fd30, nfs::file::Create_65fd30);
NFS_DIAGNOSTIC_CODE(0x0065fd30, nfs::file::Create_65fd30);
NFS_BIND_CODE(0x00662670, nfs::file::CreateAndBind_662670);
NFS_DIAGNOSTIC_CODE(0x00662670, nfs::file::CreateAndBind_662670);
NFS_BIND_CODE(0x00661760, nfs::file::CreateAndBind_662670);
NFS_DIAGNOSTIC_CODE(0x00661760, nfs::file::CreateAndBind_662670);
