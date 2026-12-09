#include "game/memory/runtime_memory.h"
#include "game/anim/world_scene/world_scene.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/anim/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::anim {
namespace {
using Plain = void NFS_THISCALL(void*);
using DeleteNode = void NFS_THISCALL(void*, unsigned);
using SetTime = void NFS_THISCALL(void*, unsigned);
using ReadId = int NFS_THISCALL(void*);
using ReadBase = void* NFS_THISCALL(void*);
struct __attribute__((may_alias)) EntityPrefix { void** volatile table; };
WorldSceneTree* TreeFromLink(WorldSceneLink* link) {
    const unsigned word = reinterpret_cast<unsigned>(link);
    return reinterpret_cast<WorldSceneTree*>(word != 0 ? word - 4u : 0u);
}
WorldSceneLink* Head(CAnimWorldScene* scene) {
    return reinterpret_cast<WorldSceneLink*>(reinterpret_cast<unsigned>(scene) + 0x10u);
}
template<class Fn> Fn* Slot(void* object, unsigned offset) {
    void** const table = static_cast<EntityPrefix*>(object)->table;
    return *reinterpret_cast<Fn* volatile*>(reinterpret_cast<unsigned>(table) + offset);
}
struct Lifetime { CAnimWorldScene* scene; volatile int stage; };
void ReleaseRing(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    if (life.stage >= 0) {
        life.stage = -1;
        CodeAt<Plain>(0x0044c230u)(Head(life.scene));
    }
}
void InitializeWorld(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    auto& scene = *life.scene;
    scene.table = reinterpret_cast<void**>(NFS_AT(rdata_008938CC, offsetof(copy::Rdata_008938CC, field_10)));
    scene.key = 0;
    scene.first = Head(&scene);
    scene.last = Head(&scene);
    life.stage = 0;
    scene.key = Named<unsigned(const char*)>(&str::Hash)(reinterpret_cast<const char*>(NFS_AT(rdata_008938CC)));
    life.stage = -1;
}
void DestroyWorld(void* payload) {
    auto& life = *static_cast<Lifetime*>(payload);
    life.scene->table = reinterpret_cast<void**>(NFS_AT(rdata_008938CC, offsetof(copy::Rdata_008938CC, field_10)));
    life.stage = 0;
    life.scene->Clear();
    life.stage = -1;
    CodeAt<Plain>(0x0044c230u)(Head(life.scene));
}
}  // namespace
CAnimWorldScene* CAnimWorldScene::Initialize() {
    Lifetime life{this, -1};
    platform::RunWithRuntimeCleanup(InitializeWorld, ReleaseRing, &life);
    return this;
}
void CAnimWorldScene::Destroy() {
    Lifetime life{this, -1};
    platform::RunWithRuntimeCleanup(DestroyWorld, ReleaseRing, &life);
}
CAnimWorldScene* CAnimWorldScene::Delete(unsigned flags) { return DeleteArgument(flags); }
CAnimWorldScene* CAnimWorldScene::DeleteArgument(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0)
        ::nfs::memory::runtime::Release(this);
    return this;
}
void CAnimWorldScene::Clear() {
    WorldSceneLink* const head = Head(this);
    if (first == head) return;
    do {
        auto* const tree = static_cast<WorldSceneTree*>(Opaque(TreeFromLink(last)));
        WorldSceneLink* const next = tree->links.next;
        WorldSceneLink* const previous = tree->links.previous;
        previous->next = next;
        next->previous = previous;
        if (tree != nullptr) Slot<DeleteNode>(tree, 0)(tree, 1);
    } while (first != head);
}
WorldSceneTree* CAnimWorldScene::FindByOwner(const void* owner) { return FindOwnerArgument(owner); }
WorldSceneTree* CAnimWorldScene::FindOwnerArgument(const void* const volatile& owner) {
    WorldSceneTree* tree = TreeFromLink(first);
    const void* const wanted = owner;
    WorldSceneTree* const end = TreeFromLink(Head(this));
    while (tree != end) {
        const void* const actual = *static_cast<const void* const volatile*>(tree->record);
        if (actual == wanted) return tree;
        tree = TreeFromLink(tree->links.next);
    }
    return nullptr;
}
WorldSceneTree* CAnimWorldScene::FindByKey(unsigned wanted) { return FindKeyArgument(wanted); }
WorldSceneTree* CAnimWorldScene::FindKeyArgument(const volatile unsigned& keyWord) {
    WorldSceneTree* tree = TreeFromLink(first);
    const unsigned wanted = keyWord;
    WorldSceneTree* const end = TreeFromLink(Head(this));
    while (tree != end) {
        if (tree->key == wanted) return tree;
        tree = TreeFromLink(tree->links.next);
    }
    return nullptr;
}
void CAnimWorldScene::UpdateTime(unsigned timeWord) { UpdateTimeArgument(timeWord); }
void CAnimWorldScene::UpdateTimeArgument(const volatile unsigned& timeWord) {
    if (*reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009260D8)) != 0 ||
        *reinterpret_cast<volatile unsigned char*>(NFS_AT(data_0090D9EC)) != 0) return;
    WorldSceneTree* tree = TreeFromLink(first);
    const unsigned captured = timeWord;
    WorldSceneTree* const end = TreeFromLink(Head(this));
    while (tree != end) {
        WorldSceneLink* const ring = &tree->entities;
        for (WorldSceneLink* link = tree->entities.next; link != ring; link = link->next) {
            void* const object = reinterpret_cast<WorldSceneEntityLink*>(link)->entity;
            Slot<SetTime>(object, 0x18)(object, captured);
        }
        tree = TreeFromLink(tree->links.next);
    }
}
void* CAnimWorldScene::FindActorTransform(int id) { return FindActorArgument(id); }
void* CAnimWorldScene::FindActorArgument(const volatile int& id) {
    WorldSceneTree* tree = TreeFromLink(first);
    WorldSceneTree* const end = TreeFromLink(Head(this));
    while (tree != end) {
        WorldSceneLink* const ring = &tree->entities;
        for (WorldSceneLink* link = tree->entities.next; link != ring; link = link->next) {
            void* const object = reinterpret_cast<WorldSceneEntityLink*>(link)->entity;
            const int found = Slot<ReadId>(object, 0xc)(object);
            if (found == id) {
                void* const base = Slot<ReadBase>(object, 0x10)(object);
                return reinterpret_cast<void*>(reinterpret_cast<unsigned>(base) + 0x60u);
            }
        }
        tree = TreeFromLink(tree->links.next);
    }
    return nullptr;
}
void CAnimWorldScene::WalkMembers() {
    WorldSceneTree* tree = TreeFromLink(first);
    WorldSceneTree* const end = TreeFromLink(Head(this));
    while (tree != end) {
        WorldSceneLink* const ring = &tree->entities;
        WorldSceneLink* link = tree->entities.next;
        while (link != ring) link = link->next;
        tree = TreeFromLink(tree->links.next);
    }
}
}  // namespace nfs::anim
