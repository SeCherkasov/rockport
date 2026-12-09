#pragma once

#include "game/sim/activity.h"

namespace nfs::attrib { struct GameplayManager; }

namespace nfs::sim {

// The online activity adds one borrowed task token to the common activity.
struct __attribute__((may_alias)) OnlineGameActivity {
    static const char* NativeTypeName();
    SimActivity activity;
    void* volatile pendingTask;

    void Destroy();
    static void* NFS_THISCALL Delete(void* storage, unsigned flags);

private:
    struct Destruction;
    void RestoreInterfaces();
    void ShutdownSessionServices(attrib::GameplayManager* manager);
    void CancelPendingTask();
    static void RunDestruction(void* payload);
    static void CompleteBaseDestruction(void* payload);
};
static_assert(offsetof(OnlineGameActivity, activity) == 0);
static_assert(offsetof(OnlineGameActivity, pendingTask) == 0x48);
static_assert(sizeof(OnlineGameActivity) == 0x4c);

}  // namespace nfs::sim
