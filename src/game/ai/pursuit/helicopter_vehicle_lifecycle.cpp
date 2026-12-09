#include "game/ai/pursuit/helicopter_vehicle_internal.h"
#include "game/ai/vehicles/dispatch_tables.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "platform/runtime_cleanup.h"

namespace nfs { unsigned HashString(const char*); }
namespace nfs::attrib { void NFS_THISCALL AIVehicle_SetGoal(void*, const unsigned*); }
namespace nfs::ai {
using namespace helicopter_detail;

void AIVehicleHelicopter::SelectExitGoal(volatile unsigned& elapsedOrGoal) {
    const char* const exitGoal = reinterpret_cast<const char*>(NFS_AT(rdata_00891174));
    StoreWord(fuelRemaining, 0u);
    // Reuse the accepted public hash boundary for the immutable goal string.
    // The actual elapsed formal becomes the key passed to both consumers.
    elapsedOrGoal = ::nfs::HashString(exitGoal);
    void* const goals = GoalsPart(*this);
    if (TableOf<GoalsTable>(goals).hasGoal(goals, &elapsedOrGoal) != 0) return;
    elapsedOrGoal = ::nfs::HashString(exitGoal);
    attrib::AIVehicle_SetGoal(this, const_cast<const unsigned*>(&elapsedOrGoal));
}

void AIVehicleHelicopter::ExecuteFuel(AIVehicleHelicopter* owner,
                                      volatile unsigned* arguments) {
    unsigned short status;
    // FST retains the wide subtraction for FCOMP while publishing F32 fuel.
    asm volatile("flds %[fuel]\n\tfsubs %[elapsed]\n\tfsts %[fuel]\n\t"
                 "fcomps %[zero]\n\tfnstsw %%ax"
        : "=a"(status), [fuel] "+m"(owner->fuelRemaining)
        : [elapsed] "m"(arguments[0]), [zero] "m"(Constant(NFS_AT(sharedFloatZero)))
        : "st", "memory");
    if ((status & 0x4500u) == 0x0100u) owner->SelectExitGoal(arguments[0]);
}

struct AIVehicleHelicopter::Destruction {
    AIVehicleHelicopter* owner;
    volatile bool baseCredit;
};
void AIVehicleHelicopter::RunDestruction(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    AIVehicleHelicopter& owner = *operation.owner;
    PublishTable(owner.base.base.base.field_0, dispatch::PursuitVehiclesAndTraffic::At<0x1c0u>());
    PublishTable(owner.base.base.base.field_8, dispatch::PursuitVehiclesAndTraffic::At<0x1b8u>());
    *reinterpret_cast<volatile Word*>(owner.base.base.base.pad_4c) = dispatch::PursuitVehiclesAndTraffic::At<0xe0u>();
    PublishTable(owner.base.base.base.field_54, dispatch::PursuitVehiclesAndTraffic::At<0xd8u>());
    PublishTable(owner.base.field_758, dispatch::PursuitVehiclesAndTraffic::At<0x48u>());
    owner.helicopterTable = reinterpret_cast<const void*>(dispatch::PursuitVehiclesAndTraffic::At<>());
    ClearActiveVehicle();
    operation.baseCredit = true;
    void* const registry = owner.helicopterRegistry;
    owner.helicopterTable = reinterpret_cast<const void*>(NFS_AT(sharedUnitAndBaseInterface, 4));
    stl::SortedRemoveValue8(registry,
        const_cast<const void*>(static_cast<const volatile void*>(&owner.helicopterTable)));
    operation.baseCredit = false;
}
void AIVehicleHelicopter::ReleaseDestruction(void* payload) {
    auto& operation = *static_cast<Destruction*>(payload);
    if (operation.baseCredit) {
        operation.baseCredit = false;
        AIVehiclePursuit::Destroy(&operation.owner->base);
    }
}
void AIVehicleHelicopter::Destroy() {
    Destruction operation{this, false};
    platform::RunWithRuntimeCleanup(RunDestruction, ReleaseDestruction, &operation);
    AIVehiclePursuit::Destroy(&base);
}
void NFS_THISCALL HelicopterDestroy(void* owner) { static_cast<AIVehicleHelicopter*>(owner)->Destroy(); }

// 0x004336E0. The flags word is captured by value before destruction.
void* NFS_THISCALL AIVehicleHelicopter::Delete(void* self, unsigned flags) {
    HelicopterDestroy(self);
    if ((flags & 1u) != 0 && self != nullptr) {
        ::nfs::memory::FastMemFree(
            ::nfs::memory::kFastMem, self, 0x8c0u, nullptr);
    }
    return self;
}
}

NFS_BIND_CODE(0x004324a0, nfs::ai::HelicopterDestroy);
NFS_DIAGNOSTIC_CODE(0x004324a0, nfs::ai::HelicopterDestroy);
NFS_BIND_CODE(0x004336e0, nfs::ai::AIVehicleHelicopter::Delete);
NFS_DIAGNOSTIC_CODE(0x004336e0, nfs::ai::AIVehicleHelicopter::Delete);
