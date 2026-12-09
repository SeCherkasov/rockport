#pragma once

#include "game/race/objects/gameplay_object.h"

#include <cstddef>

namespace nfs::race {

struct __attribute__((may_alias)) GameplayHandler {
    static constexpr GameplayObjectKind kKind = GameplayObjectKind::Handler;
    static GameplayObjectKind NFS_THISCALL KindEntry(GameplayObject*);
    static constexpr unsigned kArenaStride = 0x30;

    GameplayObject object;
    unsigned char scriptPrepared;
    unsigned char unk_29[3];

    GameplayHandler* Initialize(const unsigned* description);
    void PrepareScript(void* state);
    void ClearScript(void* state);
    void InvalidateScript();
    bool MessagePassesFilters(void* target);
    void HandleMessage(void* message);
    void Destroy();
    unsigned MessageKind() const;

private:
    const char* Name() const;
};
static_assert(offsetof(GameplayHandler, object) == 0);
static_assert(offsetof(GameplayHandler, scriptPrepared) == 0x28);
static_assert(sizeof(GameplayHandler) == 0x2c);

}  // namespace nfs::race
