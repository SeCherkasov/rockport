#include "game/memory/runtime_memory.h"
#include "game/race/session/session_race_settings.h"
#include "game/world/spatial/spacenode.h"
#include "game/memory/pools/slotpool.h"
#include "game/anim/directory/directory.h"
#include "game/anim/world_scene/world_scene.h"
#include "game/anim/world_scene/world_entity.h"
#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
}
namespace nfs::math {
void CopyMatrix4x4_444fe0(void*, const void*);
long double RandomScaled(float);
}
namespace nfs::stl {
unsigned NFS_THISCALL RingPositionOf(const void*, const void*);
void* NFS_THISCALL ListLinkTail(void*, unsigned);
}

namespace nfs::anim {
namespace {
template<class T> T volatile& Global(unsigned address) { return *reinterpret_cast<T volatile*>(address); }
struct __attribute__((may_alias)) InstanceRecord {
    unsigned unknown00;
    unsigned volatile sceneKey;
    unsigned unknown08;
    unsigned volatile flags;
    unsigned char unknown10[0x10];
    void* volatile owner;
    unsigned volatile context;
    unsigned volatile firstOverride;
    unsigned volatile secondOverride;
    void* volatile optional;
    unsigned unknown34;
    union {
        unsigned volatile rangeWord;
        unsigned char volatile ranges[4];
    };
    unsigned short volatile mode;
    unsigned short unknown3e;
    unsigned matrixWords[16];
};
struct __attribute__((may_alias)) Definition {
    unsigned unknown00;
    unsigned volatile key;
    unsigned char unknown08[8];
    unsigned volatile firstOverride;
    unsigned volatile secondOverride;
    unsigned char unknown18[0x11];
    signed char volatile parentIndex;
    unsigned short unknown2a;
    InstanceRecord* volatile record;
    unsigned char unknown30[0x40];
};
struct __attribute__((may_alias)) DefinitionLink {
    WorldSceneLink links;
    Definition* volatile definition;
};
struct __attribute__((may_alias)) SourceScene {
    unsigned char unknown00[0xc];
    unsigned volatile primaryKey;
    WorldSceneLink definitions;
};
struct __attribute__((may_alias)) Entity {
    void** volatile table;
    unsigned char unknown04[0x10];
    void* volatile tail;
    unsigned char unknown18[8];
    WorldSceneTree* volatile tree;
};
struct __attribute__((may_alias)) Tail { unsigned char unknown00[0x10]; int volatile enabled; };
struct __attribute__((may_alias)) Carrier {
    unsigned char unknown00[0x60];
    unsigned matrixWords[16];
    unsigned char unknowna0[0x54];
    int volatile dirty;
};
static_assert(sizeof(Definition) == 0x70);
static_assert(offsetof(Definition, parentIndex) == 0x29);
static_assert(offsetof(InstanceRecord, rangeWord) == 0x38);
static_assert(offsetof(InstanceRecord, matrixWords) == 0x40);
static_assert(offsetof(Entity, tree) == 0x20);
static_assert(offsetof(Carrier, dirty) == 0xf4);
using Ask = void* NFS_THISCALL(void*);
using Apply = void NFS_THISCALL(void*, void*, void*);
template<class Fn> Fn* Slot(Entity* entity, unsigned offset) {
    void** const table = entity->table;
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}
void Bump(unsigned running, unsigned highWater) {
    const unsigned old = Global<unsigned>(running);
    const int mark = Global<int>(highWater);
    const unsigned next = old + 1u;
    Global<unsigned>(running) = next;
    if (static_cast<int>(next) > mark) Global<unsigned>(highWater) = next;
}
}  // namespace
WorldSceneTree* CAnimWorldScene::InstantiateTree(void* record) { return InstantiateArgument(record); }
WorldSceneTree* CAnimWorldScene::InstantiateArgument(void* const volatile& actualRecord) {
    if (Global<unsigned>(NFS_AT(bss_009260D8)) != 0) return nullptr;
    if (Global<unsigned char>(NFS_AT(data_0090D9EC)) != 0) return nullptr;
    auto* record = static_cast<InstanceRecord*>(actualRecord);
    const unsigned range = record->rangeWord;
    if (range != 0) {
        const volatile auto& settings = race::SessionRaceSettings::Current();
        const int share = static_cast<int>(settings.trackCode) % 100;
        const int firstLow = record->ranges[1];
        const int secondLow = record->ranges[3];
        if (!(share >= firstLow && share <= static_cast<int>(range & 0xffu))) {
            if (share < secondLow) return nullptr;
            if (share > record->ranges[2]) return nullptr;
        }
    }
    const unsigned sceneKey = record->sceneKey;
    auto* const source = static_cast<SourceScene*>(WorldAnimInstanceDirectory::Shared().FindTreeDefinition(reinterpret_cast<const void*>(sceneKey)));
    if (source == nullptr) return nullptr;
    Bump(NFS_AT(data_0090D9F8), NFS_AT(data_0090D9FC));
    void* const room = reinterpret_cast<::nfs::memory::SlotPool*>(
        WorldAnimInstanceDirectory::Shared().pools[1])->Allocate();
    void* const built = room != nullptr ? static_cast<CWorldAnimEntityTree*>(room)->Initialize() : nullptr;
    auto* const tree = static_cast<WorldSceneTree*>(Opaque(built));
    tree->key = source->primaryKey;
    tree->record = record;
    tree->state = -1;
    WorldSceneLink* const ring = &source->definitions;
    const unsigned bytes = Named<decltype(stl::RingPositionOf)>(&stl::RingPositionOf)(ring, nullptr) * 4u;
    auto* const objects = static_cast<Entity**>(::nfs::memory::runtime::Allocate(bytes));
    FillBlock(objects, 0u, bytes);
    record = static_cast<InstanceRecord*>(actualRecord);
    if ((record->flags & 0x400u) != 0) Named<decltype(math::RandomScaled)>(&math::RandomScaled)(1.0f);
    if ((record->flags & 0x200u) != 0) Named<decltype(math::RandomScaled)>(&math::RandomScaled)(1.0f);
    WorldSceneLink* cursor = ring->next;
    Entity* primary = nullptr;
    Entity** output = objects;
    while (cursor != ring) {
        Definition* const definition = reinterpret_cast<DefinitionLink*>(cursor)->definition;
        const int parent = definition->parentIndex;
        void* value = nullptr;
        if (parent != -1) {
            Entity* const first = *reinterpret_cast<Entity* volatile*>(
                reinterpret_cast<unsigned>(objects) + static_cast<unsigned>(parent) * 4u);
            Slot<Ask>(first, 0x10)(first);
            const int again = definition->parentIndex;
            Entity* const second = *reinterpret_cast<Entity* volatile*>(
                reinterpret_cast<unsigned>(objects) + static_cast<unsigned>(again) * 4u);
            value = Slot<Ask>(second, 0x10)(second);
        }
        Bump(NFS_AT(data_0090D9F0), NFS_AT(data_0090D9F4));
        void* const space = reinterpret_cast<::nfs::memory::SlotPool*>(
            WorldAnimInstanceDirectory::Shared().pools[0])->Allocate();
        void* const made = space != nullptr ? static_cast<CWorldAnimEntity*>(space)->Initialize() : nullptr;
        auto* const entity = static_cast<Entity*>(Opaque(made));
        *reinterpret_cast<Entity* volatile*>(output) = entity;
        entity->tree = tree;
        ++output;
        alignas(16) Definition shape;
        CopyWords(&shape, definition, 0x1c);
        record = static_cast<InstanceRecord*>(actualRecord);
        if (record->optional != nullptr) record->flags = record->flags | 0x40u;
        const unsigned first = record->firstOverride;
        void* const owner = record->owner;
        const unsigned second = record->secondOverride;
        shape.firstOverride = first;
        tree->ownerWord = reinterpret_cast<unsigned>(owner);
        const unsigned context = record->context;
        shape.secondOverride = second;
        shape.record = record;
        tree->contextWord = context;
        if (owner != nullptr) tree->state = 0;
        else if (record->mode != 0) tree->state = 2;
        Slot<Apply>(entity, 4)(entity, &shape, value);
        const unsigned key = definition->key;
        if (key == source->primaryKey) {
            primary = entity;
            auto* const carrier = static_cast<Carrier*>(Slot<Ask>(entity, 0x10)(entity));
            Named<decltype(math::CopyMatrix4x4_444fe0)>(&math::CopyMatrix4x4_444fe0)(
                carrier->matrixWords, record->matrixWords);
            if (carrier->dirty == 0)
                ::nfs::world::SpaceNode::MarkSubtreeDirty(reinterpret_cast<::nfs::world::SpaceNode*>(carrier));
        }
        Named<decltype(stl::ListLinkTail)>(&stl::ListLinkTail)(&tree->entities, reinterpret_cast<unsigned>(entity));
        if (record->owner == nullptr && record->mode == 0) {
            auto* const tail = static_cast<Tail*>(entity->tail);
            if (tail != nullptr) tail->enabled = 1;
        }
        cursor = cursor->next;
    }
    tree->primaryEntity = primary;
    WorldSceneLink* const tail = last;
    WorldSceneLink* const link = &tree->links;
    tail->next = link;
    last = link;
    tree->links.previous = tail;
    tree->links.next = reinterpret_cast<WorldSceneLink*>(reinterpret_cast<unsigned>(this) + 0x10u);
    ::nfs::memory::runtime::Release(objects);
    return tree;
}
}  // namespace nfs::anim
