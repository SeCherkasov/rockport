#pragma once
#include <cstddef>
#include "game/anim/world_scene/entity_tree.h"

namespace nfs::anim {
struct WorldSceneEntries;
struct __attribute__((may_alias)) CAnimWorldScene {
    union { void* field_0; void** volatile table; };
    unsigned char pad_4[8];
    union { unsigned field_c; unsigned volatile key; };
    union { unsigned char* field_10; WorldSceneLink* volatile first; };
    union { void* field_14; WorldSceneLink* volatile last; };

    CAnimWorldScene* Initialize();
    void Destroy();
    CAnimWorldScene* Delete(unsigned flags);
    void Clear();
    WorldSceneTree* FindByOwner(const void* owner);
    WorldSceneTree* FindByKey(unsigned key);
    void UpdateTime(unsigned timeWord);
    void* FindActorTransform(int id);
    void WalkMembers();
    WorldSceneTree* InstantiateTree(void* record);

private:
    friend struct WorldSceneEntries;
    CAnimWorldScene* DeleteArgument(const volatile unsigned& flags);
    WorldSceneTree* FindOwnerArgument(const void* const volatile& owner);
    WorldSceneTree* FindKeyArgument(const volatile unsigned& wanted);
    void UpdateTimeArgument(const volatile unsigned& timeWord);
    void* FindActorArgument(const volatile int& id);
    WorldSceneTree* InstantiateArgument(void* const volatile& record);
};
static_assert(sizeof(CAnimWorldScene) == 0x18);
static_assert(offsetof(CAnimWorldScene, table) == 0);
static_assert(offsetof(CAnimWorldScene, key) == 0xc);
static_assert(offsetof(CAnimWorldScene, first) == 0x10);
static_assert(offsetof(CAnimWorldScene, last) == 0x14);
static_assert(offsetof(CAnimWorldScene, field_0) == 0);
static_assert(offsetof(CAnimWorldScene, field_c) == 0xc);
static_assert(offsetof(CAnimWorldScene, field_10) == 0x10);
static_assert(offsetof(CAnimWorldScene, field_14) == 0x14);
static_assert(sizeof(WorldSceneLink) == 8);
static_assert(sizeof(WorldSceneTree) == 0x2c);
static_assert(offsetof(WorldSceneTree, links) == 4);
static_assert(offsetof(WorldSceneTree, entities) == 0x14);
static_assert(offsetof(WorldSceneTree, record) == 0x24);
static_assert(offsetof(WorldSceneEntityLink, entity) == 8);
}  // namespace nfs::anim
