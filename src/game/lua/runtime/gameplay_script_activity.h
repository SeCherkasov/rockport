#pragma once

#include "core/original.h"
#include "game/sim/activity.h"

namespace nfs::lua {

// Own construction allocates 0x4c bytes; the activity interface is at +0x2c.
struct __attribute__((may_alias)) GameplayScriptActivity {
    sim::SimActivity activity;
    void* volatile gameplayTask;

    static GameplayScriptActivity* NFS_THISCALL Initialize(
        GameplayScriptActivity* self, unsigned first, unsigned second,
        unsigned third, unsigned reserved);
    static void* Create(unsigned first, unsigned second, unsigned third);

private:
    struct Construction;
    struct Factory;
    void InstallInterfaces();
    void SubscribeGameplayTask();
    static void StartGameScripts();
    static void Construct(void* payload);
    static void UnwindBase(void* payload);
    static void AllocateAndConstruct(void* payload);
    static void UnwindAllocation(void* payload);
};
static_assert(sizeof(GameplayScriptActivity) == 0x4c);
static_assert(offsetof(GameplayScriptActivity, gameplayTask) == 0x48);

} // namespace nfs::lua
