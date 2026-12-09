#include "game/world/scenery/scenery_group_registry.h"
#include "game/world/original_data/owned_record_names.h"
#include "game/anim/world_scene/animated_prop_reset.h"
#include "game/world/legacy/visiblesectionmanager.h"
#include "game/world/roads/trackpathmanager.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/world/original_data/objects.h"

namespace nfs::str { unsigned Hash(const char*); }
namespace nfs::world {
const void* VisibleSectionManager_GetGroupInfo(const char*);
namespace {
template<class T> T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
using GroupInfoFn = const void*(const char*);
using StringHashFn = unsigned(const char*);
using FindGroupFn = void*(unsigned);
inline const char* Text(unsigned address) { return reinterpret_cast<const char*>(address); }
}  // namespace

// 0x0064b410; retains the established normal execution policy.
void SceneryGroupRegistry::EnableNamed(const char* name, unsigned flag) {
    if (::nfs::Named<GroupInfoFn>(&::nfs::world::VisibleSectionManager_GetGroupInfo)(name) == nullptr) {
        return;
    }

    const unsigned key = ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(name);
    SceneryGroupRegistry::RememberRequestedKey(&::nfs::world::VisibleSectionManager::Shared(), key);
    SceneryGroupRegistry::Enable(key, flag);
    TrackPathManager::Get().EnableBarriers(name);
}

// 0x0064b460; retains the established normal execution policy.
void SceneryGroupRegistry::EnableDoorGroup() {
    const char* const name = Text(NFS_AT(doorSceneryGroupName));

    if (::nfs::CodeAt<FindGroupFn>(0x00728c60u)(
            ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(name)) != nullptr &&
        ::nfs::Named<GroupInfoFn>(&::nfs::world::VisibleSectionManager_GetGroupInfo)(name) != nullptr) {
        const unsigned key = ::nfs::Named<StringHashFn>(&::nfs::str::Hash)(name);
        SceneryGroupRegistry::RememberRequestedKey(&::nfs::world::VisibleSectionManager::Shared(), key);
        SceneryGroupRegistry::Enable(key, 0u);
        TrackPathManager::Get().EnableBarriers(name);
    }

    ::nfs::anim::AnimatedPropReset::CloseChopshopDoors();
}

// 0x00659660; retains the established normal execution policy.
void SceneryGroupRegistry::ResetBarriersAndGroups() {
    TrackPathManager::Get().ClearBarrierFlags();
    ::nfs::FillWords(VisibleSectionManager::Shared().field_6430, 0u, 0x100u);
    SceneryGroupRegistry::DisableAll();
    SceneryGroupRegistry::EnableDoorGroup();
}

// 0x00725060; retains the established normal execution policy.
void NFS_THISCALL SceneryGroupRegistry::RememberRequestedKey(VisibleSectionManager* entry, unsigned value) {
    void* const self = entry;
    auto* const manager = static_cast<VisibleSectionManager*>(self);
    auto* const table = reinterpret_cast<unsigned char*>(manager->field_6430);
    unsigned index = 0;
    while (At<unsigned>(table, index * 4) != 0) {
        ++index;
        if (index >= 0x100) {
            return;
        }
    }
    At<unsigned>(table, index * 4) = value;
}

// 0x00725090; retains the established normal execution policy.
void NFS_THISCALL SceneryGroupRegistry::ForgetRequestedKey(VisibleSectionManager* entry, unsigned value) {
    void* const self = entry;
    auto* const manager = static_cast<VisibleSectionManager*>(self);
    for (unsigned index = 0; index < 0x100; ++index) {
        unsigned& cell = manager->field_6430[index];
        if (cell == value) {
            cell = 0;
        }
    }
}

}  // namespace nfs::world

NFS_BIND_CODE(0x0064b410, nfs::world::SceneryGroupRegistry::EnableNamed);
NFS_DIAGNOSTIC_CODE(0x0064b410, nfs::world::SceneryGroupRegistry::EnableNamed);
NFS_BIND_CODE(0x0064b460, nfs::world::SceneryGroupRegistry::EnableDoorGroup);
NFS_DIAGNOSTIC_CODE(0x0064b460, nfs::world::SceneryGroupRegistry::EnableDoorGroup);
NFS_BIND_CODE(0x00659660, nfs::world::SceneryGroupRegistry::ResetBarriersAndGroups);
NFS_DIAGNOSTIC_CODE(0x00659660, nfs::world::SceneryGroupRegistry::ResetBarriersAndGroups);
NFS_BIND_CODE(0x00725060, nfs::world::SceneryGroupRegistry::RememberRequestedKey);
NFS_DIAGNOSTIC_CODE(0x00725060, nfs::world::SceneryGroupRegistry::RememberRequestedKey);
NFS_BIND_CODE(0x00725090, nfs::world::SceneryGroupRegistry::ForgetRequestedKey);
NFS_DIAGNOSTIC_CODE(0x00725090, nfs::world::SceneryGroupRegistry::ForgetRequestedKey);
