#include "game/sim/activity.h"
#include "game/sim/entity.h"
#include "game/sim/object_lists.h"
#include "core/hook.h"

namespace nfs::sim {

bool ActivityInterface::Retire() {
    const unsigned owner = reinterpret_cast<unsigned>(this) - 0x2cu;
    auto* const activity = reinterpret_cast<SimActivity*>(owner);
    activity->retirementRequested = 1u;
    return ActivityObjectLists().Retire(owner);
}

bool EntityInterface::Retire() {
    const unsigned owner = reinterpret_cast<unsigned>(this) - 0x2cu;
    auto* const entity = reinterpret_cast<Entity*>(owner);
    entity->enrollment.inactive = 1u;
    return EntityObjectLists().Retire(owner);
}

bool NFS_THISCALL RetireActivity(void* interface) {
    return static_cast<ActivityInterface*>(interface)->Retire();
}
bool NFS_THISCALL RetireEntity(void* interface) {
    return static_cast<EntityInterface*>(interface)->Retire();
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f6f00, nfs::sim::RetireActivity);
NFS_DIAGNOSTIC_CODE(0x006f6f00, nfs::sim::RetireActivity);
NFS_BIND_CODE(0x006f6f30, nfs::sim::RetireEntity);
NFS_DIAGNOSTIC_CODE(0x006f6f30, nfs::sim::RetireEntity);
