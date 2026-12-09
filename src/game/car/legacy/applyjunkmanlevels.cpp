#include "game/attrib/collections/collection_handle.h"
#include "core/field.h"
#include "core/fill.h"
#include "core/hook.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/attrib/instances/attrib.h"

#include "game/attrib/instances/attrib.h"

namespace nfs::car {
void Reapply_67c220(void* object, unsigned slot);;
using Reapply_67c220Fn = void(void* object, unsigned slot);;
}  // namespace nfs::car

// Forward declarations of the bodies this file calls by name;
// their definitions live in their own translation units.
namespace nfs::attrib {
CollectionHandle* NFS_THISCALL HandleAssign(CollectionHandle* self, const CollectionHandle* other);
bool InstallJunkmanSlot_678150(CollectionHandle* target, unsigned slot);
bool JunkmanSlotWithinLimit_6785a0(CollectionHandle* handle, unsigned slot);
bool Physics_Upgrades_SetLevel(CollectionHandle* handle, unsigned slot, int level);
void NFS_THISCALL HandleRelease(CollectionHandle* self);
void NFS_THISCALL HandleStepToParent(CollectionHandle* self);
}  // namespace nfs::attrib
namespace nfs::car {
}  // namespace nfs::car



// ApplyJunkmanLevels, zPhysics.obj.

namespace nfs::car {
// 0x0067F800. Cdecl (target, levels), bare `ret`, answers a byte: apply a
// whole set of junkman levels to a car's collection, or nothing. The work is
// done on a copy of the target (0x00403C30), stepped to its parent when it
// owns its data. Every one of the seven slots must be within its limit
// (0x006785A0) before and after; each slot's level is set from `levels[slot]`
// (0x00678AD0), and then either installed (0x00678150) when bit `slot` of
// `levels[7]` is set, or handed to 0x0067C220 when it is not. Any refusal
// releases the copy and answers false; only the full pass assigns the copy
// back over the target. The exception frame only releases the copy during an
// unwind this build cannot produce, and is not reproduced.
using LevelsStepFn = decltype(attrib::HandleStepToParent);
using LevelsReleaseFn = decltype(attrib::HandleRelease);
using LevelsAssignFn = decltype(attrib::HandleAssign);
using LevelsSlotFn = bool(attrib::CollectionHandle* handle, unsigned slot);
using LevelsSetFn = bool(attrib::CollectionHandle* handle, unsigned slot,
                         int level);
using LevelsPairFn = void(attrib::CollectionHandle* handle, unsigned slot);

namespace {

bool AllSlotsWithinLimit(attrib::CollectionHandle* work) {
    for (unsigned slot = 0; slot < 7; ++slot) {
        if (!::nfs::Named<LevelsSlotFn>(&::nfs::attrib::JunkmanSlotWithinLimit_6785a0)(work, slot)) {
            return false;
        }
    }
    return true;
}

}  // namespace

bool ApplyJunkmanLevels_67f800(attrib::CollectionHandle* target,
                               const int* levels) {
    attrib::CollectionHandle work;
    attrib::CollectionHandle::CopyPhysicsVehicle(&work, target);
    if ((work.flags & 0x1u) != 0) {
        ::nfs::Named<LevelsStepFn>(&::nfs::attrib::HandleStepToParent)(&work);
    }
    bool applied = AllSlotsWithinLimit(&work);
    for (unsigned slot = 0; applied && slot < 7; ++slot) {
        if (!::nfs::Named<LevelsSetFn>(&::nfs::attrib::Physics_Upgrades_SetLevel)(&work, slot, levels[slot])) {
            applied = false;
        } else if ((static_cast<unsigned>(levels[7]) & (1u << slot)) != 0) {
            applied = ::nfs::Named<LevelsSlotFn>(&::nfs::attrib::InstallJunkmanSlot_678150)(&work, slot);
        } else {
            ::nfs::Named<::nfs::car::Reapply_67c220Fn>(&::nfs::car::Reapply_67c220)(&work, slot);
        }
    }
    if (applied) {
        applied = AllSlotsWithinLimit(&work);
    }
    if (applied) {
        ::nfs::Named<LevelsAssignFn>(&::nfs::attrib::HandleAssign)(target, &work);
    }
    ::nfs::Named<LevelsReleaseFn>(&::nfs::attrib::HandleRelease)(&work);
    return applied;
}

}  // namespace nfs::car

NFS_BIND_CODE(0x0067f800, nfs::car::ApplyJunkmanLevels_67f800);
NFS_DIAGNOSTIC_CODE(0x0067f800, nfs::car::ApplyJunkmanLevels_67f800);
