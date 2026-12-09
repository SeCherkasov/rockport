#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/race/status/race_publication.h"
#include "game/init/world_load_names.h"
#include "game/sim/online_game_activity.h"
#include "game/memory/legacy/memory.h"
#include "core/hook.h"

#include "core/original.h"
#include "game/attrib/vaults/gameplay_manager.h"
#include "game/lua/bindings/registry_lifecycle.h"
#include "game/lua/runtime/lua_runtime.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"
#include "game/init/original_data/objects.h"

namespace nfs::sim {

struct OnlineGameActivity::Destruction {
    OnlineGameActivity* owner;
    attrib::GameplayManager* manager;
    volatile bool baseArmed;
};

void OnlineGameActivity::RestoreInterfaces() {
    activity.object.table = NFS_AT(onlineActivityObjectDispatch);
    activity.object.taskInterface.table = NFS_AT(onlineActivityTaskDispatch);
    activity.activityInterface.link.table = NFS_AT(onlineActivityLinkDispatch);
    activity.listener.table = NFS_AT(onlineActivityListenerDispatch);
}

void OnlineGameActivity::ShutdownSessionServices(attrib::GameplayManager* manager) {
    manager->Empty();
    lua::BindingRegistry::ReleaseGlobal();
    lua::BinderyStorage::Release();
    lua::SubscriptionRegistry::ReleaseGlobal();
    lua::LuaRuntime::ShutdownGlobal();
    race::ReleasePublishedRaceStatus();
}

void OnlineGameActivity::CancelPendingTask() {
    // The token is borrowed only after every session shutdown has returned.
    activity.object.RemoveTask(pendingTask);
}

void OnlineGameActivity::RunDestruction(void* payload) {
    auto& destruction = *static_cast<Destruction*>(payload);
    // Native state0 owns only the base activity, including during cancellation.
    destruction.baseArmed = true;
    destruction.owner->ShutdownSessionServices(destruction.manager);
    destruction.owner->CancelPendingTask();
    CompleteBaseDestruction(payload);
}

void OnlineGameActivity::CompleteBaseDestruction(void* payload) {
    auto& destruction = *static_cast<Destruction*>(payload);
    if (destruction.baseArmed) {
        // State0 -> -1 precedes both the normal and exceptional base call.
        destruction.baseArmed = false;
        destruction.owner->activity.Destroy();
    }
}

void OnlineGameActivity::Destroy() {
    RestoreInterfaces();
    // 6F8C08 holds this global receiver before state0 is armed at 6F8C0E.
    auto* const manager = ::nfs::attrib::GameplayManager::Current();
    Destruction destruction{this, manager, false};
    platform::RunWithRuntimeCleanup(
        &RunDestruction, &CompleteBaseDestruction, &destruction);
}

}  // namespace nfs::sim

namespace nfs::sim { void NFS_THISCALL Destroy_6f8bd0(void*); }

namespace nfs::sim {
// 0x006F9FA0: native4; flags remain by value across destruction.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL OnlineGameActivity::Delete(void* storage, unsigned flags) {
    ::nfs::sim::Destroy_6f8bd0(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x4c, nullptr);
    }
    return storage;
}

template <unsigned Offset>
void* NFS_THISCALL DeleteOnlineGameActivityFromInterface(void* face, unsigned flags) {
    return OnlineGameActivity::Delete(static_cast<char*>(face) - Offset, flags);
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006f9fa0, nfs::sim::OnlineGameActivity::Delete);
NFS_DIAGNOSTIC_CODE(0x006f9fa0, nfs::sim::OnlineGameActivity::Delete);

NFS_BIND_CODE(0x006f8c80, nfs::sim::DeleteOnlineGameActivityFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f8c80, nfs::sim::DeleteOnlineGameActivityFromInterface<0x08u>);
NFS_BIND_CODE(0x006f8c90, nfs::sim::DeleteOnlineGameActivityFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f8c90, nfs::sim::DeleteOnlineGameActivityFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f8ca0, nfs::sim::DeleteOnlineGameActivityFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f8ca0, nfs::sim::DeleteOnlineGameActivityFromInterface<0x38u>);

namespace nfs::sim {
const char* OnlineGameActivity::NativeTypeName() {
    return init::world_load_names::OnlineGame.Text();
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f8b50, nfs::sim::OnlineGameActivity::NativeTypeName);
NFS_DIAGNOSTIC_CODE(0x006f8b50, nfs::sim::OnlineGameActivity::NativeTypeName);
