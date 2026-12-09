#pragma once

#include "game/race/objects/gameplay_object.h"

namespace nfs::race {

struct __attribute__((may_alias)) GameplayState {
    static constexpr GameplayObjectKind kKind = GameplayObjectKind::State;
    static GameplayObjectKind NFS_THISCALL KindEntry(GameplayObject*);
    static constexpr unsigned kArenaStride = 0x30;

    GameplayObject object;

    GameplayState* Initialize(const unsigned* description);
    void Destroy();
    static GameplayState* Delete(GameplayState* state, unsigned flags);
};
static_assert(offsetof(GameplayState, object) == 0);
static_assert(sizeof(GameplayState) == 0x28);

}  // namespace nfs::race
