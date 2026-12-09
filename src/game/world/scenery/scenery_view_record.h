#pragma once

#include <cstddef>

namespace nfs::world {

// One item shared by the scenery cull writer and the bucket renderer.
struct __attribute__((may_alias)) SceneryBucketItem {
    unsigned taggedModel;
    void* transform;
    void* descriptor;
};
static_assert(sizeof(SceneryBucketItem) == 0xc);
static_assert(offsetof(SceneryBucketItem, transform) == 4);
static_assert(offsetof(SceneryBucketItem, descriptor) == 8);

// One view submission in GrandSceneryCullInfo. The first 0x80 bytes are
// populated by other view preparation stages and remain opaque here.
struct __attribute__((may_alias)) SceneryViewRecord {
    unsigned char unk_00[0x80];
    void* view;
    unsigned renderFlags;
    unsigned char unk_88[0x48];

    void Initialize(void* sourceView, unsigned flags);
    static void* BindView(void* sourceView, SceneryViewRecord* record);
};
static_assert(offsetof(SceneryViewRecord, view) == 0x80);
static_assert(offsetof(SceneryViewRecord, renderFlags) == 0x84);
static_assert(sizeof(SceneryViewRecord) == 0xd0);

}  // namespace nfs::world
