#include "core/original_data/shared/simulation_dispatch_tables.h"
#include "game/ai/actions/registered_activity_tables.h"
#include "game/net/legacy/richpresence.h"
#include "game/sim/race_activity_shutdown.h"
#include "game/memory/legacy/memory.h"
#include "game/sim/vehicle_cache_interface.h"

#include "core/hook.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::net { void* OnceObject_793910(); }

namespace nfs::sim {

__attribute__((naked, noipa)) unsigned char NFS_THISCALL RaceShutdownNestedListenerDefaultSlot1(const RegisteredInterface*) {
    asm volatile("xorb %%al, %%al\n\tret" ::: "eax", "cc");
}

struct RaceActivityShutdown::Destruction {
    RaceActivityShutdown* owner;
    volatile int stage;
};

void RaceActivityShutdown::RestoreInterfaces() {
    activity.object.table = NFS_AT(onlineGameObjectDispatch);
    activity.object.taskInterface.table = NFS_AT(onlineGameTaskDispatch);
    activity.activityInterface.link.table = NFS_AT(onlineGameActivityLinkDispatch);
    activity.listener.table = NFS_AT(onlineGameListenerDispatch);
    listener48.table = NFS_AT(onlineGameTimeDispatch);
    listener50.table = NFS_AT(onlineGameLoadingDispatch);
    coupledListener.table = NFS_AT(onlineGameVehicleCacheDispatch);
    nestedListener.table = NFS_AT(onlineGameControlsDispatch);
}

__attribute__((naked, noipa)) void RaceActivityShutdown::StopRacingPresence(
    [[maybe_unused]] volatile int* stage) {
    // 6F8A80..96: the SetIsRacing word exists across the singleton callback.
    asm volatile("mov 4(%%esp),%%edx\n\tpush $0\n\t"
                 ".cfi_adjust_cfa_offset 4\n\tmovl $4,(%%edx)\n\t"
                 "call %P[instance]\n\tmov %%eax,%%ecx\n\t"
                 "call %P[set]\n\t"
                 ".cfi_adjust_cfa_offset -4\n\tret"
                 :: [instance] "i"(&net::OnceObject_793910),
                    [set] "i"(&net::RichPresence::SetRacingEntry) : "memory");
}

void RaceActivityShutdown::RetireListener(RegisteredInterface& listener,
                                        Destruction& destruction,
                                        int nextStage) {
    listener.table = NFS_AT(sharedUnitAndBaseInterface,
                           offsetof(copy::SharedUnitAndBaseInterface, deleteCallback));
    auto* const registry = static_cast<InterfaceRegistry*>(listener.registry);
    // The actual registry load precedes disarming this listener's own credit.
    destruction.stage = nextStage;
    registry->Remove(&listener);
}

void RaceActivityShutdown::RetireCoupledListener(Destruction& destruction) {
    // State3 -> 2 precedes the coupled table and nested-component callback.
    destruction.stage = 2;
    coupledListener.table = NFS_AT(registeredAiInterfaceTables, offsetof(::nfs::copy::RegisteredAiInterfaceTables, vehicleCache));
    VehicleCacheInterface::ReleaseMembership(&nestedListener);
    coupledListener.table = NFS_AT(sharedUnitAndBaseInterface,
                                  offsetof(copy::SharedUnitAndBaseInterface, deleteCallback));
    auto* const registry = static_cast<InterfaceRegistry*>(coupledListener.registry);
    registry->Remove(&coupledListener);
}

void RaceActivityShutdown::RunDestruction(void* payload) {
    auto& destruction = *static_cast<Destruction*>(payload);
    RaceActivityShutdown* const owner = destruction.owner;
    StopRacingPresence(&destruction.stage);
    *reinterpret_cast<unsigned volatile*>(NFS_AT(bss_0092C678)) = 0;
    RetireListener(owner->nestedListener, destruction, 3);
    owner->RetireCoupledListener(destruction);
    RetireListener(owner->listener50, destruction, 1);
    RetireListener(owner->listener48, destruction, 0);
    destruction.stage = -1;
    owner->activity.Destroy();
}

void RaceActivityShutdown::ReleaseCredit(void* payload) {
    auto& destruction = *static_cast<Destruction*>(payload);
    RaceActivityShutdown* const owner = destruction.owner;
    using Release = void NFS_THISCALL(void*);
    // These are the distinct own EH targets, not normal unregister operations.
    switch (destruction.stage) {
    case 4:
        destruction.stage = 3;
        CodeAt<Release>(0x006edc00u)(owner ? &owner->nestedListener : nullptr);
        break;
    case 3:
        destruction.stage = 2;
        CodeAt<Release>(0x0042e310u)(owner ? &owner->coupledListener : nullptr);
        break;
    case 2:
        destruction.stage = 1;
        CodeAt<Release>(0x006e82f0u)(owner ? &owner->listener50 : nullptr);
        break;
    case 1:
        destruction.stage = 0;
        CodeAt<Release>(0x006e8290u)(owner ? &owner->listener48 : nullptr);
        break;
    case 0:
        destruction.stage = -1;
        reinterpret_cast<SimActivity*>(owner)->Destroy();
        break;
    }
}

void RaceActivityShutdown::ReleaseRemaining(void* payload) {
    auto& destruction = *static_cast<Destruction*>(payload);
    while (destruction.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}

void RaceActivityShutdown::Destroy() {
    RestoreInterfaces();
    Destruction destruction{this, -1};
    platform::RunWithRuntimeCleanup(RunDestruction, ReleaseRemaining, &destruction);
}

void NFS_THISCALL DestroyRaceActivity(void* self) {
    static_cast<RaceActivityShutdown*>(self)->Destroy();
}


// 0x006F9DE0: native callers supply four-byte stack alignment.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL RaceActivityShutdown::Delete(void* storage, unsigned flags) {
    static_cast<RaceActivityShutdown*>(storage)->Destroy();
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x84, nullptr);
    }
    return storage;
}

template <unsigned Offset>
void* NFS_THISCALL DeleteRaceActivityShutdownFromInterface(void* face, unsigned flags) {
    return RaceActivityShutdown::Delete(static_cast<char*>(face) - Offset, flags);
}
} // namespace nfs::sim

NFS_BIND_CODE(0x006f8a20, nfs::sim::DestroyRaceActivity);
NFS_DIAGNOSTIC_CODE(0x006f8a20, nfs::sim::DestroyRaceActivity);

NFS_BIND_CODE(0x006f9de0, nfs::sim::RaceActivityShutdown::Delete);
NFS_DIAGNOSTIC_CODE(0x006f9de0, nfs::sim::RaceActivityShutdown::Delete);

NFS_BIND_CODE(0x006f8b60, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x08u>);
NFS_DIAGNOSTIC_CODE(0x006f8b60, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x08u>);
NFS_BIND_CODE(0x006f8b70, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x2cu>);
NFS_DIAGNOSTIC_CODE(0x006f8b70, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x2cu>);
NFS_BIND_CODE(0x006f8b80, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x38u>);
NFS_DIAGNOSTIC_CODE(0x006f8b80, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x38u>);
NFS_BIND_CODE(0x006f8b90, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x48u>);
NFS_DIAGNOSTIC_CODE(0x006f8b90, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x48u>);
NFS_BIND_CODE(0x006f8ba0, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x50u>);
NFS_DIAGNOSTIC_CODE(0x006f8ba0, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x50u>);
NFS_BIND_CODE(0x006f8bb0, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x58u>);
NFS_DIAGNOSTIC_CODE(0x006f8bb0, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x58u>);
NFS_BIND_CODE(0x006f8bc0, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x60u>);
NFS_DIAGNOSTIC_CODE(0x006f8bc0, nfs::sim::DeleteRaceActivityShutdownFromInterface<0x60u>);

NFS_BIND_CODE(0x006f8b30, nfs::sim::RaceShutdownNestedListenerDefaultSlot1);
NFS_DIAGNOSTIC_CODE(0x006f8b30, nfs::sim::RaceShutdownNestedListenerDefaultSlot1);
