#include "game/memory/pools/pooled_list_nodes.h"
#include "game/anim/directory/directory.h"

#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/objpool.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"


namespace nfs::anim {
namespace {

struct __attribute__((may_alias)) ValueEntry {
    DirectoryLink links;
    const void* volatile value;
};
static_assert(offsetof(ValueEntry, value) == 8);

bool Suspended() {
    if (*reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_009260D8)) != 0) return true;
    return *reinterpret_cast<const volatile unsigned char*>(NFS_AT(data_0090D9EC)) != 0;
}

DirectoryLink* FindValue(DirectoryLink& head, DirectoryLink* node, const void* value) {
    while (node != &head) {
        if (reinterpret_cast<ValueEntry*>(node)->value == value) return node;
        node = node->next;
    }
    return nullptr;
}

void Unlink(DirectoryLink* node) {
    DirectoryLink* const next = node->next;
    DirectoryLink* const previous = node->previous;
    previous->next = next;
    next->previous = previous;
}

void RemoveValue(DirectoryLink& head, const void* const volatile& argument) {
    DirectoryLink* const first = head.next;
    if (first == &head) return;
    const void* const value = argument;
    DirectoryLink* const node = FindValue(head, first, value);
    if (node == nullptr) return;
    Unlink(node);
    memory::PooledListNodes::Release(node);
}

}  // namespace

void WorldAnimInstanceDirectory::AppendInstanceValue(unsigned value) {
    AppendInstanceValueArgument(value);
}
void WorldAnimInstanceDirectory::AppendInstanceValueArgument(const volatile unsigned& value) {
    if (Suspended()) return;
    if (poolsReady == 0) InitializePools();
    const unsigned captured = value;
    reinterpret_cast<containers::RingLinks*>(&instances)->AppendValue(captured);
}

void WorldAnimInstanceDirectory::RemoveInstanceValue(const void* value) {
    RemoveInstanceValueArgument(value);
}
void WorldAnimInstanceDirectory::RemoveInstanceValueArgument(const void* const volatile& value) {
    if (Suspended()) return;
    RemoveValue(instances, value);
}

void WorldAnimInstanceDirectory::RemoveLoadedPayload(const void* value) {
    RemoveLoadedArgumentValue(value);
}
void WorldAnimInstanceDirectory::RemoveLoadedArgumentValue(const void* const volatile& value) {
    if (Suspended()) return;
    RemoveValue(loadedPayloads, value);
}

void WorldAnimInstanceDirectory::RemoveInstance(const void* value) {
    RemoveInstanceArgument(value);
}
void WorldAnimInstanceDirectory::RemoveInstanceArgument(const void* const volatile& value) {
    if (Suspended()) return;
    DirectoryLink* const first = activeInstances.next;
    // The native capture occurs even for an empty first ring and survives free.
    const void* const captured = value;
    DirectoryLink* const pooled = FindValue(activeInstances, first, captured);
    if (pooled != nullptr) {
        Unlink(pooled);
        auto& liveCount = *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090DA94));
        const unsigned live = liveCount;
        void* const pool = WorldAnimInstanceDirectory::Shared().pools[4];
        liveCount = live - 1u;
        memory::ObjPool::ReleaseObjectTo(static_cast<memory::ObjPool*>(pool), pooled);
    }
    DirectoryLink* const listed = FindValue(unknown3c, unknown3c.next, captured);
    if (listed != nullptr) {
        Unlink(listed);
        memory::PooledListNodes::Release(listed);
    }
}

}  // namespace nfs::anim
