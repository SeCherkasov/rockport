#pragma once

#include "game/race/objects/gameplay_object.h"

namespace nfs::race {

struct __attribute__((may_alias)) GameplayMarker {
    static constexpr GameplayObjectKind kKind = GameplayObjectKind::Marker;
    static GameplayObjectKind NFS_THISCALL KindEntry(GameplayObject*);
    struct Words { unsigned x, y, z; };
    GameplayObject object;
    Words position;
    Words direction;

    GameplayMarker* Initialize(const unsigned* description);
    void Destroy();

private:
    struct Construction {
        GameplayMarker* marker;
        const unsigned* description;
        volatile int stage;
    };
    static void ConstructPlacement(void* payload);
    static void UnwindConstruction(void* payload);
};
static_assert(offsetof(GameplayMarker, object) == 0);
static_assert(offsetof(GameplayMarker, position) == 0x28);
static_assert(offsetof(GameplayMarker, direction) == 0x34);
static_assert(sizeof(GameplayMarker) == 0x40);

}  // namespace nfs::race
