#pragma once

#include <cstddef>

namespace nfs::anim {
struct EntityTreeEntries;
struct __attribute__((may_alias)) WorldSceneLink {
    WorldSceneLink* volatile next;
    WorldSceneLink* volatile previous;
};
struct __attribute__((may_alias)) WorldSceneEntityLink {
    WorldSceneLink links;
    void* volatile entity;
};

// The constructor initializes through +20; InstantiateTree also publishes +24/+28.
// Outer links and the final two words are deliberately untouched by Initialize.
struct __attribute__((may_alias)) CWorldAnimEntityTree {
    union { void* field_0; void** volatile table; };
    union {
        struct { void* field_4; void* field_8; };
        WorldSceneLink links;
    };
    union { unsigned field_c; unsigned volatile key; };
    union { void* field_10; void* volatile primaryEntity; };
    union {
        struct { void* field_14; void* field_18; };
        WorldSceneLink entities;
    };
    union { unsigned field_1c; unsigned volatile ownerWord; };
    union { unsigned field_20; unsigned volatile contextWord; };
    void* volatile record;
    int volatile state;

    CWorldAnimEntityTree* Initialize();
    void Destroy();
    CWorldAnimEntityTree* Delete(unsigned flags);
    // Time is transported as a raw floating-point word.
    void SetTime(unsigned timeWord);
    void Pause();
    void Play();
    void Stop();

private:
    friend struct EntityTreeEntries;
    CWorldAnimEntityTree* DeleteArgument(const volatile unsigned& flags);
    void SetTimeArgument(const volatile unsigned& timeWord);
};
using WorldSceneTree = CWorldAnimEntityTree;
static_assert(sizeof(CWorldAnimEntityTree) == 0x2c);
static_assert(sizeof(WorldSceneLink) == 8);
static_assert(offsetof(WorldSceneEntityLink, entity) == 8);
static_assert(offsetof(CWorldAnimEntityTree, table) == 0);
static_assert(offsetof(CWorldAnimEntityTree, links) == 4);
static_assert(offsetof(CWorldAnimEntityTree, key) == 0xc);
static_assert(offsetof(CWorldAnimEntityTree, primaryEntity) == 0x10);
static_assert(offsetof(CWorldAnimEntityTree, entities) == 0x14);
static_assert(offsetof(CWorldAnimEntityTree, ownerWord) == 0x1c);
static_assert(offsetof(CWorldAnimEntityTree, contextWord) == 0x20);
static_assert(offsetof(CWorldAnimEntityTree, record) == 0x24);
static_assert(offsetof(CWorldAnimEntityTree, state) == 0x28);
static_assert(offsetof(CWorldAnimEntityTree, field_0) == 0);
static_assert(offsetof(CWorldAnimEntityTree, field_4) == 4);
static_assert(offsetof(CWorldAnimEntityTree, field_8) == 8);
static_assert(offsetof(CWorldAnimEntityTree, field_c) == 0xc);
static_assert(offsetof(CWorldAnimEntityTree, field_10) == 0x10);
static_assert(offsetof(CWorldAnimEntityTree, field_14) == 0x14);
static_assert(offsetof(CWorldAnimEntityTree, field_18) == 0x18);
static_assert(offsetof(CWorldAnimEntityTree, field_1c) == 0x1c);
static_assert(offsetof(CWorldAnimEntityTree, field_20) == 0x20);
}  // namespace nfs::anim
