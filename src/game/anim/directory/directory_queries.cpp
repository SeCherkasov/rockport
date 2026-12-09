#include "game/anim/directory/directory.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/anim/original_data/objects.h"

namespace nfs::stl { unsigned NFS_THISCALL RingPositionOf(const void*, const void*); }
namespace nfs::anim {
namespace {
struct __attribute__((may_alias)) DefinitionNode {
    void** volatile table;
    DirectoryLink links;
    unsigned volatile key;
};
struct __attribute__((may_alias)) PayloadEntry {
    DirectoryLink links;
    void* volatile payload;
    void* volatile instance;
};
struct __attribute__((may_alias)) Payload {
    unsigned unknown00;
    const void* volatile key;
};
struct __attribute__((may_alias)) Instance {
    unsigned char unknown00[0x1c];
    const void* volatile owner;
};
bool Suspended() {
    if (*reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009260D8)) != 0) return true;
    return *reinterpret_cast<volatile unsigned char*>(NFS_AT(data_0090D9EC)) != 0;
}
DefinitionNode* NodeOf(DirectoryLink* link) {
    return reinterpret_cast<DefinitionNode*>(link != nullptr ? reinterpret_cast<unsigned>(link) - 4u : 0u);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    auto* const table = *reinterpret_cast<unsigned char* volatile*>(object);
    return *reinterpret_cast<Fn* volatile*>(table + offset);
}
}  // namespace
void WorldAnimInstanceDirectory::EnsurePools() {
    InitializePools();
}
void* WorldAnimInstanceDirectory::GetScenario(int index) { return GetScenarioArgument(index); }
void* WorldAnimInstanceDirectory::GetScenarioArgument(const volatile int& index) {
    if (Suspended()) return nullptr;
    if (poolsReady == 0) EnsurePools();
    const int selected = index;
    if (selected <= -1 || selected >= 3) return nullptr;
    return scenarios[selected];
}
int WorldAnimInstanceDirectory::CountInstances() {
    if (Suspended() || *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009260D8)) != 0) return -1;
    return static_cast<int>(Named<decltype(stl::RingPositionOf)>(&stl::RingPositionOf)(&instances, nullptr));
}
void* WorldAnimInstanceDirectory::FindInstanceByOwner(const void* owner) { return FindInstanceArgument(owner); }
void* WorldAnimInstanceDirectory::FindInstanceArgument(const void* const volatile& owner) {
    if (Suspended()) return nullptr;
    DirectoryLink* link = activeInstances.next;
    DirectoryLink* const head = &activeInstances;
    if (link == head) return nullptr;
    const void* const wanted = owner;
    do {
        auto* const entry = reinterpret_cast<PayloadEntry*>(link);
        auto* const instance = static_cast<Instance*>(entry->instance);
        if (instance != nullptr && instance->owner == wanted) return entry->instance;
        link = link->next;
    } while (link != head);
    return nullptr;
}
void* WorldAnimInstanceDirectory::FindTreeDefinition(const void* key) { return FindTreeArgument(key); }
void* WorldAnimInstanceDirectory::FindTreeArgument(const void* const volatile& key) {
    if (Suspended()) return nullptr;
    if (poolsReady == 0) EnsurePools();
    DefinitionNode* node = NodeOf(treeDefinitions.next);
    DirectoryLink* const head = &treeDefinitions;
    const unsigned wanted = reinterpret_cast<unsigned>(key);
    for (;;) {
        DefinitionNode* const sentinel = NodeOf(head);
        if (node == sentinel) return nullptr;
        if (node->key == wanted) return node;
        node = NodeOf(node->links.next);
    }
}
void* WorldAnimInstanceDirectory::FindLoadedPayload(const void* key) { return FindLoadedArgument(key); }
void* WorldAnimInstanceDirectory::FindLoadedArgument(const void* const volatile& key) {
    if (Suspended()) return nullptr;
    if (poolsReady == 0) EnsurePools();
    DirectoryLink* link = loadedPayloads.next;
    DirectoryLink* const head = &loadedPayloads;
    if (link == head) return nullptr;
    const void* const wanted = key;
    do {
        auto* const payload = static_cast<Payload*>(reinterpret_cast<PayloadEntry*>(link)->payload);
        if (payload->key == wanted) return payload;
        link = link->next;
    } while (link != head);
    return nullptr;
}
void WorldAnimInstanceDirectory::AppendLoadedPayload(unsigned value) { AppendLoadedArgument(value); }
void WorldAnimInstanceDirectory::AppendLoadedArgument(const volatile unsigned& value) {
    if (Suspended()) return;
    if (poolsReady == 0) EnsurePools();
    const unsigned captured = value;
    reinterpret_cast<containers::RingLinks*>(&loadedPayloads)->AppendValue(captured);
}
void WorldAnimInstanceDirectory::AppendTreeDefinition(void* entry) { AppendTreeArgument(entry); }
void WorldAnimInstanceDirectory::AppendTreeArgument(void* const volatile& entry) {
    if (Suspended()) return;
    if (poolsReady == 0) EnsurePools();
    void* const captured = entry;
    auto* const link = Opaque(reinterpret_cast<DirectoryLink*>(captured != nullptr ? reinterpret_cast<unsigned>(captured) + 4u : 0u));
    DirectoryLink* const tail = treeDefinitions.previous;
    tail->next = link;
    treeDefinitions.previous = link;
    link->previous = tail;
    link->next = &treeDefinitions;
}
void WorldAnimInstanceDirectory::RemoveTreeDefinitions() {
    if (Suspended()) return;
    DirectoryLink* const head = &treeDefinitions;
    if (treeDefinitions.next == head) return;
    do {
        auto* const node = Opaque(NodeOf(treeDefinitions.previous));
        DirectoryLink* const next = node->links.next;
        DirectoryLink* const previous = node->links.previous;
        previous->next = next;
        next->previous = previous;
        if (node != nullptr) Slot<void NFS_THISCALL(void*, unsigned)>(node, 0)(node, 1);
    } while (treeDefinitions.next != head);
}
}  // namespace nfs::anim
