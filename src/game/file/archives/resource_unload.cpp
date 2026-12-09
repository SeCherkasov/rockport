#include "game/file/archives/resource_file.h"
#include "game/file/file_storage.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/objpool.h"
#include "game/runtime/exit_registry.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
namespace {

ListNode* LoadedResources() {
    return Opaque(ResourceFileRing());
}

void NFS_THISCALL DestroyResourceNode(void* node) {
    static_cast<ResourceFile*>(node)->Destroy();
}

void NFS_THISCALL ReleaseResourceRing(containers::RingLinks* ring) {
    ring->DrainPooled(&DestroyResourceNode, OpaqueAt<memory::ObjPool*>(NFS_AT(bss_00925878)));
}

void ReleaseLoadedResources() {
    ReleaseResourceRing(reinterpret_cast<containers::RingLinks*>(LoadedResources()));
}

int InitializeLoadedResources() {
    containers::RingLinks::InitializeSentinel(
        reinterpret_cast<containers::RingLinks*>(LoadedResources()));
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseLoadedResources);
}

}  // namespace

void ResourceFile::Unload(ResourceFile* file) {
    if (file == nullptr) return;
    while (file->loaded == 0) ResourceLoading::Service();
    ListNode* const previous = file->link.prev;
    ListNode* const next = file->link.next;
    previous->next = next;
    next->prev = previous;
    file->Destroy();
    auto* const pool = *OpaqueAt<memory::ObjPool*>(NFS_AT(bss_00925878));
    pool->ReleaseObject(file);
}

void ResourceFile::UnloadKind(unsigned kind) {
    ListNode* const head = LoadedResources();
    for (;;) {
        ListNode* node = head->prev;
        while (node != head && reinterpret_cast<ResourceFile*>(node)->kind != kind) {
            node = node->prev;
        }
        if (node == head) return;
        // Destruction and callbacks invalidate traversal: restart at the tail.
        Unload(reinterpret_cast<ResourceFile*>(node));
    }
}

void UnloadResourceFile_663f00(void* file) {
    ResourceFile::Unload(static_cast<ResourceFile*>(file));
}
}  // namespace nfs::file
NFS_BIND_CODE(0x00663f00, nfs::file::UnloadResourceFile_663f00);
NFS_DIAGNOSTIC_CODE(0x00663f00, nfs::file::UnloadResourceFile_663f00);

NFS_BIND_CODE(0x0065c8a0, nfs::file::ReleaseResourceRing);
NFS_DIAGNOSTIC_CODE(0x0065c8a0, nfs::file::ReleaseResourceRing);
NFS_BIND_CODE(0x00886c70, nfs::file::InitializeLoadedResources);
NFS_DIAGNOSTIC_CODE(0x00886c70, nfs::file::InitializeLoadedResources);
