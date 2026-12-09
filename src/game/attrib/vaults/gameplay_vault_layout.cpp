#include "game/world/triggers/world_publication.h"
#include "game/attrib/vaults/gameplay_vault_runtime.h"
#include "game/attrib/vaults/gameplay_vault.h"
#include "game/attrib/vaults/gameplay_collections.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/containers/linked_list.h"
#include "game/memory/pools/fast_memory.h"
#include "game/memory/runtime_memory.h"
#include "game/race/activities/gameplay_activity.h"
#include "game/race/characters/gameplay_character.h"
#include "game/race/handlers/gameplay_handler.h"
#include "game/race/states/gameplay_state.h"
#include "game/race/placements/gameplay_marker.h"
#include "game/race/placements/gameplay_trigger.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::attrib {
unsigned CountGameplayCollectionKeys_5e5330(unsigned collectionKey);
}
namespace nfs::stl { void NFS_THISCALL ElementFree_5eeed0(void*); }
namespace nfs::world { void NFS_THISCALL ClearAllFireOnExit_77ce50(void*); }

namespace nfs::attrib {
namespace {
template<class T> T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}

using Group = GameplayVaultRuntime::Group;
using Construct = race::GameplayObject*(unsigned char*, const unsigned*);


race::GameplayObject* ConstructHandler(unsigned char* storage, const unsigned* description) {
    return &reinterpret_cast<race::GameplayHandler*>(storage)->Initialize(description)->object;
}
race::GameplayObject* ConstructState(unsigned char* storage, const unsigned* description) {
    return &reinterpret_cast<race::GameplayState*>(storage)->Initialize(description)->object;
}
race::GameplayObject* ConstructActivity(unsigned char* storage, const unsigned* description) {
    return &reinterpret_cast<race::GameplayActivity*>(storage)->Initialize(description)->object;
}
race::GameplayObject* ConstructCharacter(unsigned char* storage, const unsigned* description) {
    return &reinterpret_cast<race::GameplayCharacter*>(storage)->Initialize(description)->object;
}
race::GameplayObject* ConstructMarker(unsigned char* storage, const unsigned* description) {
    return &reinterpret_cast<race::GameplayMarker*>(storage)->Initialize(description)->object;
}
race::GameplayObject* ConstructTrigger(unsigned char* storage, const unsigned* description) {
    return &reinterpret_cast<race::GameplayTrigger*>(storage)->Initialize(description)->object;
}

struct GroupDefinition {
    GameplayCollectionKind category;
    unsigned stride;
    Construct* construct;
};
GroupDefinition Definition(Group group) {
    switch (group) {
    case Group::Activities:
        return {GameplayCollectionKind::Activities, sizeof(race::GameplayActivity), ConstructActivity};
    case Group::Characters:
        return {GameplayCollectionKind::Characters, sizeof(race::GameplayCharacter), ConstructCharacter};
    case Group::MessageHandlers:
        return {GameplayCollectionKind::MessageHandlers, race::GameplayHandler::kArenaStride, ConstructHandler};
    case Group::Markers:
        return {GameplayCollectionKind::Markers, sizeof(race::GameplayMarker), ConstructMarker};
    case Group::States:
        return {GameplayCollectionKind::States, race::GameplayState::kArenaStride, ConstructState};
    case Group::Triggers:
        return {GameplayCollectionKind::Triggers, race::GameplayTrigger::kArenaStride, ConstructTrigger};
    }
    __builtin_unreachable();
}
}

struct GameplayVaultRuntime::LayoutOperation {
    GameplayVaultRuntime* runtime;
    Group group;
    GroupDefinition definition;
    ChunkImage* const* imageSlot;
    unsigned char* records;
    containers::NodeList keys;
    volatile int stage;
    unsigned bytes;
};

void GameplayVaultRuntime::ReleaseFailedKeys(void* payload) {
    auto& operation = *static_cast<LayoutOperation*>(payload);
    if (operation.stage >= 0) {
        // Native state1's placement delete (5da8f0) is a bare ret; it never
        // destroys an arena object. Both states continue into list cleanup.
        operation.stage = -1;
        stl::ElementFree_5eeed0(&operation.keys);
    }
}

void GameplayVaultRuntime::BuildGroup(void* payload) {
    auto& operation = *static_cast<LayoutOperation*>(payload);
    operation.keys.head = static_cast<containers::RingLinks*>(::nfs::containers::NodeList::CreateSentinel(0xcu));
    operation.keys.size = 0;
    // The sentinel constructor owns failure until it returns.
    operation.stage = 0;
    GameplayCollections::Gather(operation.definition.category, operation.imageSlot,
                                &operation.keys, nullptr, nullptr);
    containers::RingLinks* const sentinel = operation.keys.head;
    auto* node = static_cast<containers::RingValueNode*>(sentinel->next);
    const unsigned base = reinterpret_cast<unsigned>(operation.records);
    unsigned record = base;
    unsigned data = base + operation.keys.size * operation.definition.stride;
    unsigned count = 0;
    while (node != reinterpret_cast<containers::RingValueNode*>(sentinel)) {
        struct Description { unsigned key; unsigned record; } description{node->value, record};
        operation.stage = 1;
        race::GameplayObject* built = nullptr;
        if (record != 0) {
            built = operation.definition.construct(reinterpret_cast<unsigned char*>(record),
                                                   &description.key);
        }
        operation.stage = 0;
        const unsigned units = CountGameplayCollectionKeys_5e5330(description.key);
        built = Opaque(built);
        auto* const storage = static_cast<volatile race::GameplayObject*>(built);
        storage->references = reinterpret_cast<GameplayEntryReference*>(data);
        storage->referenceCount = 0;
        node = static_cast<containers::RingValueNode*>(node->links.next);
        ++count;
        record += operation.definition.stride;
        data += units * 8u;
    }
    const unsigned index = static_cast<unsigned>(operation.group);
    auto& runtime = *static_cast<volatile GameplayVaultRuntime*>(operation.runtime);
    runtime.counts[index] = count;
    runtime.strides[index] = operation.definition.stride;
    runtime.bases[index] = operation.records;
    operation.bytes = (data - base + 15u) & ~15u;

    // Normal inline list teardown captures the head once and does not clear
    // the list's size. Native unwind uses the separate provider above.
    auto* first = static_cast<containers::RingLinks*>(sentinel->next);
    auto& links = *static_cast<volatile containers::RingLinks*>(sentinel);
    links.next = sentinel;
    operation.stage = -1;
    links.previous = sentinel;
    while (first != sentinel) {
        auto* const next = static_cast<containers::RingLinks*>(first->next);
        memory::FastMem::Global().Free(first, sizeof(containers::RingValueNode), nullptr);
        first = next;
    }
    memory::FastMem::Global().Free(sentinel, sizeof(containers::RingValueNode), nullptr);
}

unsigned GameplayVaultRuntime::LayoutGroup(Group group, ChunkImage* const* imageSlot,
                                          unsigned char* records) {
    LayoutOperation operation;
    operation.runtime = this;
    operation.group = group;
    operation.definition = Definition(group);
    operation.imageSlot = imageSlot;
    operation.records = records;
    operation.stage = -1;
    platform::RunWithRuntimeCleanup(BuildGroup, ReleaseFailedKeys, &operation);
    return operation.bytes;
}

void GameplayVaultRuntime::Initialize(GameplayVault* owner) {
    auto& storage = *static_cast<volatile GameplayVaultRuntime*>(this);
    storage.vault = owner;
    storage.recordsBegin = reinterpret_cast<unsigned char*>(this) + sizeof(GameplayVaultRuntime);
    for (unsigned index = 0; index < 6; ++index) {
        storage.counts[index] = 0;
        storage.strides[index] = 0;
        storage.bases[index] = nullptr;
    }
}

void GameplayVaultRuntime::Layout() {
    auto& storage = *static_cast<volatile GameplayVaultRuntime*>(this);
    unsigned cursor = reinterpret_cast<unsigned>(storage.recordsBegin);
    constexpr Group order[] = {Group::MessageHandlers, Group::States, Group::Activities,
                               Group::Characters, Group::Markers, Group::Triggers};
    for (Group group : order) {
        // Each constructor may replace the vault pointer published by callbacks.
        auto* const imageSlot = reinterpret_cast<ChunkImage* const*>(storage.vault);
        cursor += LayoutGroup(group, imageSlot, reinterpret_cast<unsigned char*>(cursor));
    }
}

void GameplayVaultRuntime::ClearGroup(Group group) {
    const unsigned index = static_cast<unsigned>(group);
    const unsigned stride = Definition(group).stride;
    auto& storage = *static_cast<volatile GameplayVaultRuntime*>(this);
    unsigned count = storage.counts[index];
    unsigned cursor = reinterpret_cast<unsigned>(storage.bases[index]);
    for (unsigned item = 0; item < count; ++item, cursor += stride) {
        using Destroy = void NFS_THISCALL(void*, unsigned);
        void* const object = reinterpret_cast<void*>(cursor);
        auto* const destroy = reinterpret_cast<Destroy*>(
            (*static_cast<void***>(object))[0]);
        destroy(object, 0);
        // Destruction may change the count, but not this group's captured base
        // or its fixed record size (the inline loops at 5f609b..5f61b0).
        count = storage.counts[index];
    }
    storage.counts[index] = 0;
    storage.strides[index] = 0;
    storage.bases[index] = nullptr;
}

void GameplayVaultRuntime::Clear() {
    constexpr Group order[] = {Group::Triggers, Group::Markers, Group::Characters,
                               Group::Activities, Group::States, Group::MessageHandlers};
    for (Group group : order) {
        ClearGroup(group);
    }
    auto& storage = *static_cast<volatile GameplayVaultRuntime*>(this);
    storage.vault = nullptr;
    storage.recordsBegin = nullptr;
}

void GameplayVaultRuntime::Destroy() {
    Clear();
    void* const world = Global<void*>(NFS_AT(publishedWorldTriggerManager));
    if (world != nullptr) {
        world::ClearAllFireOnExit_77ce50(world);
    }
}

GameplayVaultRuntime* GameplayVaultRuntime::Delete(GameplayVaultRuntime* runtime,
                                                unsigned flags) {
    runtime->Destroy();
    if ((flags & 1u) != 0) {
        memory::runtime::Release(runtime);
    }
    return runtime;
}

void GameplayVault::Activate() {
    auto& storage = *static_cast<volatile GameplayVault*>(this);
    auto* const runtime = static_cast<GameplayVaultRuntime*>(storage.gatherData);
    if (runtime != nullptr) {
        runtime->Initialize(this);
    }
    GameplayVaultRuntime* const again = static_cast<GameplayVaultRuntime*>(storage.gatherData);
    storage.activationState = again;
    again->Layout();
}

void GameplayVault::Deactivate() {
    activationState->Destroy();
    // The callback can replace activationState; the captured vault is cleared.
    activationState = nullptr;
}

}  // namespace nfs::attrib
