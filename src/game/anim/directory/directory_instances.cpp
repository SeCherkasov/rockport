#include "game/memory/pools/slotpool.h"
#include "game/anim/directory/directory.h"

#include "core/original.h"
#include "game/memory/pools/objpool.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::memory {
}
namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) InstanceEntry {
    DirectoryLink links;
    void* volatile value;
    unsigned volatile instanceWord;
};
struct __attribute__((may_alias)) DefinitionEntry {
    void** volatile table;
    DirectoryLink links;
    const void* volatile key;
};
static_assert(offsetof(InstanceEntry, value) == 8);
static_assert(offsetof(InstanceEntry, instanceWord) == 0xc);
static_assert(sizeof(InstanceEntry) == 0x10);
static_assert(offsetof(DefinitionEntry, links) == 4);
static_assert(offsetof(DefinitionEntry, key) == 0xc);
using AddInfo = void NFS_THISCALL(void*, void*);
using DeleteDefinition = void* NFS_THISCALL(void*, unsigned);
bool Suspended() {
    if (*reinterpret_cast<const volatile unsigned*>(NFS_AT(bss_009260D8)) != 0) return true;
    return *reinterpret_cast<const volatile unsigned char*>(NFS_AT(data_0090D9EC)) != 0;
}
unsigned volatile& LiveCount() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090DA94));
}
int volatile& PeakCount() {
    return *reinterpret_cast<volatile int*>(NFS_AT(data_0090DA98));
}
void* CurrentPool() {
    return WorldAnimInstanceDirectory::Shared().pools[4];
}
DefinitionEntry* DefinitionOf(DirectoryLink* link) {
    const unsigned word = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<DefinitionEntry*>(word != 0 ? word - 4u : 0u);
}
}  // namespace

void WorldAnimInstanceDirectory::AddInstance(void* value) {
    AddInstanceArgument(value);
}
void WorldAnimInstanceDirectory::AddInstanceArgument(void* const volatile& value) {
    if (Suspended()) return;
    if (poolsReady == 0) InitializePools();
    void* const savedValue = value;
    CodeAt<AddInfo>(0x0044c1f0u)(&unknown3c, savedValue);
    const unsigned live = LiveCount();
    const int peak = PeakCount();
    const unsigned incremented = live + 1u;
    LiveCount() = incremented;
    if (static_cast<int>(incremented) > peak) PeakCount() = static_cast<int>(incremented);
    auto* const entry = static_cast<InstanceEntry*>(
        reinterpret_cast<::nfs::memory::SlotPool*>(CurrentPool())->Allocate());
    if (entry != nullptr) {
        entry->instanceWord = 0;
        entry->value = nullptr;
    }
    // The original also faults on this first store if allocation failed.
    entry->value = savedValue;
    entry->instanceWord = 0;
    DirectoryLink* const tail = activeInstances.previous;
    tail->next = &entry->links;
    activeInstances.previous = &entry->links;
    entry->links.previous = tail;
    entry->links.next = &activeInstances;
}
void WorldAnimInstanceDirectory::RemoveAllInstanceEntries() {
    if (Suspended()) return;
    while (activeInstances.next != &activeInstances) {
        DirectoryLink* const node = activeInstances.previous;
        // This reverse drain reads previous before next, unlike the other drains.
        DirectoryLink* const previous = node->previous;
        DirectoryLink* const next = node->next;
        previous->next = next;
        next->previous = previous;
        const unsigned live = LiveCount();
        void* const pool = CurrentPool();
        LiveCount() = live - 1u;
        memory::ObjPool::ReleaseObjectTo(static_cast<memory::ObjPool*>(pool), node);
    }
}
bool WorldAnimInstanceDirectory::PrepareDefinitionRemoval(
    const void* const volatile& key, DefinitionDispatch& dispatch) {
    if (Suspended()) return false;
    DefinitionEntry* node = DefinitionOf(treeDefinitions.next);
    const void* const wanted = key;
    DefinitionEntry* const sentinel = DefinitionOf(&treeDefinitions);
    while (node != sentinel) {
        if (node->key == wanted) {
            DirectoryLink* const next = node->links.next;
            DirectoryLink* const previous = node->links.previous;
            previous->next = next;
            next->previous = previous;
            dispatch.table = node->table;
            dispatch.node = node;
            return true;
        }
        node = DefinitionOf(node->links.next);
    }
    return false;
}
void WorldAnimInstanceDirectory::RemoveTreeDefinition(const void* key) {
    DefinitionDispatch dispatch;
    if (!PrepareDefinitionRemoval(key, dispatch)) return;
    // Public value calls own a flags cell; the physical entry tail-forwards its cell.
    const unsigned flags = 1;
    auto* const destroy = *reinterpret_cast<DeleteDefinition* volatile*>(dispatch.table);
    destroy(dispatch.node, flags);
}
}  // namespace nfs::anim
