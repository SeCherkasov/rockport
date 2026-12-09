#include "game/sim/online_world_loading.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::sim {

// Compatibility faces retain the original thiscall receivers.
void NFS_THISCALL OnlineGame_OnWorldLoaded(void* self) {
    static_cast<OnlineGameWorld*>(self)->OnWorldLoaded();
}

int NFS_THISCALL Step_6f2e70(void* self, int state) {
    return static_cast<OnlineWorldLoading*>(self)->Step(state);
}

}  // namespace nfs::sim

NFS_BIND_CODE(0x006f2d70, nfs::sim::OnlineGame_OnWorldLoaded);
NFS_DIAGNOSTIC_CODE(0x006f2d70, nfs::sim::OnlineGame_OnWorldLoaded);
NFS_BIND_CODE(0x006f2e70, nfs::sim::Step_6f2e70);
NFS_DIAGNOSTIC_CODE(0x006f2e70, nfs::sim::Step_6f2e70);
