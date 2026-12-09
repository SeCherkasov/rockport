#include "game/anim/directory/directory.h"
#include "game/memory/pools/pooled_list_nodes.h"
#include "game/anim/world_scene/entity_tree.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::anim {
namespace {
using Call = void NFS_THISCALL(void*);
using DeleteEntity = void NFS_THISCALL(void*, unsigned);
using SetEntityTime = void NFS_THISCALL(void*, unsigned);
using ReadObject = void* NFS_THISCALL(void*);
struct __attribute__((may_alias)) Controller {
    unsigned char unknown00[0x10];
    int volatile playbackState;
    unsigned char unknown14[0x50];
    unsigned volatile unknown64;
};
struct __attribute__((may_alias)) Entity {
    void** volatile table;
    unsigned char unknown04[0x10];
    Controller* volatile controller;
};
struct __attribute__((may_alias)) ControlledObject {
    unsigned char unknown00[0x28];
    unsigned char volatile playbackFlag;
};
static_assert(offsetof(Entity, controller) == 0x14);
static_assert(offsetof(Controller, playbackState) == 0x10);
static_assert(offsetof(Controller, unknown64) == 0x64);
static_assert(offsetof(ControlledObject, playbackFlag) == 0x28);
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void** const table = static_cast<Entity*>(object)->table;
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}
Entity* Payload(WorldSceneLink* link) {
    return static_cast<Entity*>(reinterpret_cast<WorldSceneEntityLink*>(link)->entity);
}
void Unlink(WorldSceneLink* link, WorldSceneLink* next, WorldSceneLink* previous) {
    previous->next = next;
    next->previous = previous;
    ::nfs::memory::PooledListNodes::Release(link);
}
struct Lifetime { CWorldAnimEntityTree* tree; volatile int stage; };
void ReleaseLinks(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    if (life.stage >= 0) {
        life.stage = -1;
        CodeAt<Call>(0x0044e0f0u)(&life.tree->entities);
    }
}
void DestroyTree(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    auto& tree = *life.tree;
    tree.table = reinterpret_cast<void**>(NFS_AT(rdata_00893AD0, 0x10));
    WorldSceneLink* const head = &tree.entities;
    WorldSceneLink* const first = tree.entities.next;
    life.stage = 0;
    if (first != head) {
        do {
            WorldSceneLink* const link = tree.entities.previous;
            WorldSceneLink* const next = link->next;
            WorldSceneLink* const previous = link->previous;
            Entity* const entity = Payload(link);
            Unlink(link, next, previous);
            Slot<Call>(entity, 8)(entity);
            Slot<DeleteEntity>(entity, 0)(entity, 1);
        } while (tree.entities.next != head);
    }
    // The normal inline ring cleanup captures its first node before disarming.
    WorldSceneLink* link = tree.entities.next;
    life.stage = -1;
    while (link != head) {
        WorldSceneLink* const next = link->next;
        WorldSceneLink* const previous = link->previous;
        Unlink(link, next, previous);
        link = tree.entities.next;
    }
}
}  // namespace

CWorldAnimEntityTree* CWorldAnimEntityTree::Initialize() {
    table = reinterpret_cast<void**>(NFS_AT(rdata_00893AD0, 0x10));
    entities.next = &entities;
    entities.previous = &entities;
    key = 0;
    primaryEntity = nullptr;
    ownerWord = 0;
    contextWord = 0;
    return this;
}
void CWorldAnimEntityTree::Destroy() {
    Lifetime life{this, -1};
    platform::RunWithRuntimeCleanup(DestroyTree, ReleaseLinks, &life);
}
CWorldAnimEntityTree* CWorldAnimEntityTree::Delete(unsigned flags) { return DeleteArgument(flags); }
CWorldAnimEntityTree* CWorldAnimEntityTree::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        auto* const count = reinterpret_cast<volatile unsigned*>(NFS_AT(data_0090D9F8));
        const unsigned old = *count;
        *count = old - 1u;
        void* const pool = WorldAnimInstanceDirectory::Shared().pools[1];
        CodeAt<void(void*, void*)>(0x00463ca0u)(pool, this);
    }
    return this;
}
void CWorldAnimEntityTree::SetTime(unsigned timeWord) { SetTimeArgument(timeWord); }
void CWorldAnimEntityTree::SetTimeArgument(const volatile unsigned& timeWord) {
    WorldSceneLink* link = entities.next;
    WorldSceneLink* const head = &entities;
    if (link == head) return;
    const unsigned captured = timeWord;
    do {
        Entity* const entity = Payload(link);
        Slot<SetEntityTime>(entity, 0x14)(entity, captured);
        link = link->next;
    } while (link != head);
}
void CWorldAnimEntityTree::Pause() {
    WorldSceneLink* const head = &entities;
    for (WorldSceneLink* link = entities.next; link != head; link = link->next) {
        Entity* const entity = Payload(link);
        Controller* const control = entity->controller;
        if (control != nullptr) control->playbackState = 2;
        if (Slot<ReadObject>(entity, 0x20)(entity) != nullptr) {
            auto* const object = static_cast<ControlledObject*>(Slot<ReadObject>(entity, 0x20)(entity));
            object->playbackFlag = 1;
        }
    }
}
void CWorldAnimEntityTree::Play() {
    WorldSceneLink* const head = &entities;
    for (WorldSceneLink* link = entities.next; link != head; link = link->next) {
        Entity* const entity = Payload(link);
        Controller* const control = entity->controller;
        if (control != nullptr && control->playbackState != 1) control->playbackState = 1;
        if (Slot<ReadObject>(entity, 0x20)(entity) != nullptr) {
            auto* const object = static_cast<ControlledObject*>(Slot<ReadObject>(entity, 0x20)(entity));
            object->playbackFlag = 1;
        }
    }
}
void CWorldAnimEntityTree::Stop() {
    WorldSceneLink* const head = &entities;
    for (WorldSceneLink* link = entities.next; link != head; link = link->next) {
        Entity* const entity = Payload(link);
        Controller* const control = entity->controller;
        if (control != nullptr) {
            control->playbackState = 0;
            control->unknown64 = 0;
        }
        if (Slot<ReadObject>(entity, 0x20)(entity) != nullptr) {
            auto* const object = static_cast<ControlledObject*>(Slot<ReadObject>(entity, 0x20)(entity));
            object->playbackFlag = 0;
        }
    }
}
}  // namespace nfs::anim
