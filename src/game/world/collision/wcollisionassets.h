#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::world {

struct WTrigger;

// WCollisionAssets, as its methods read it. Offsets written with two types
// stay At<> in the bodies and are not fields here. The size is not known
// here.
struct WCollisionAssets {
    unsigned char pad_0[0x20];
    unsigned field_20;

    // 783B60: incoming ECX is unused; one stack word, RET4, AL result.
    static bool NFS_STDCALL AddTrigger(WTrigger* trigger);
    static void RemoveTrigger(WTrigger* trigger);

    static void NFS_THISCALL LoadCollisionPack(void* self, void* chunk);
    static void NFS_THISCALL UnloadCollisionPack(void* self, unsigned chunk);
    static int HandleLoadMessage(void* message);
    static int HandleUnloadMessage(void* message);

private:
    struct PackLifecycle;
};

static_assert(offsetof(WCollisionAssets, field_20) == 0x20);

}  // namespace nfs::world
