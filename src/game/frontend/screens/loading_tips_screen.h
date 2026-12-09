#pragma once

#include "core/original.h"
#include "game/frontend/screens/base_screen.h"

namespace nfs::frontend {

// Only the shared screen prefix is observed. The complete allocation size and
// factory are unknown; this type does not introduce an allocation policy.
struct LoadingTipsScreen {
    BaseScreen base;

    LoadingTipsScreen* Initialize(volatile unsigned& setupCell);
    void Destroy();
    // Native 58F050 ignores its stack word and never frees the object.
    static LoadingTipsScreen* NFS_THISCALL DestroyAndReturn(
        LoadingTipsScreen* screen, unsigned ignoredWord);
};
static_assert(offsetof(LoadingTipsScreen, base) == 0);

}  // namespace nfs::frontend
