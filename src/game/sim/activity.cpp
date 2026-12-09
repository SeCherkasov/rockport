#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "core/original_data/shared/camera_support_tables.h"
#include "game/sim/interface_registry.h"
#include "game/sim/activity.h"
#include "core/hook.h"
#include "game/memory/legacy/memory.h"
#include "game/containers/linked_list.h"
#include "game/sim/object_lists.h"
#include "game/memory/pools/fast_memory.h"
#include "core/opaque.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
namespace {

struct Lifetime {
    SimActivity* activity;
    unsigned kind;
    bool constructing;
    volatile int stage = -1;
    ActivitySubscription* volatile allocated = nullptr;
};
void* Member(const Lifetime& state, unsigned offset) {
    const unsigned address = Opaque(reinterpret_cast<unsigned>(state.activity));
    return reinterpret_cast<void*>(state.constructing || address != 0u
                                      ? address + offset : 0u);
}
void RemoveRegistration(void* member) {
    const unsigned address = reinterpret_cast<unsigned>(member);
    const unsigned key = address != 0u ? address - 0x40u : 0u;
    ActivityObjectLists().Remove(key);
}
void ReleaseRemaining(void*);
void ReleaseCredit(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    switch (state.stage) {
        case 4:
            state.stage = 3;
            {
                ActivitySubscription* const allocated = state.allocated;
                if (allocated != nullptr)
                    memory::FastMem::Global().Free(allocated, 20u, nullptr);
            }
            break;
        case 3:
            state.stage = 2;
            static_cast<RegisteredInterface*>(Member(state, 0x38u))->Release();
            break;
        case 2:
            state.stage = 1;
            static_cast<ActivityInterface*>(Member(state, 0x2cu))->Destroy();
            break;
        case 1:
            state.stage = 0;
            RemoveRegistration(Member(state, 0x40u));
            break;
        case 0:
            state.stage = -1;
            state.activity->object.Destroy();
            break;
    }
}
void ReleaseRemaining(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    if (state.stage >= 0)
        platform::RunWithRuntimeCleanup(ReleaseCredit, ReleaseRemaining, payload);
}
void PublishTables(SimActivity* activity) {
    activity->object.table = NFS_AT(rdata_008B0798, 0xb4u);
    activity->object.taskInterface.table = NFS_AT(rdata_008B0798, 0xacu);
    activity->activityInterface.link.table = NFS_AT(rdata_008B0798, 0x98u);
    activity->listener.table = NFS_AT(rdata_008B0798, 0x7cu);
}
void ConstructActivity(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    SimActivity* const activity = state.activity;
    SimObject::Initialize(activity, state.kind + 3u);
    state.stage = 0;
    activity->retirementRequested = 0;
    ActivityObjectLists().Register(reinterpret_cast<unsigned>(activity));
    state.stage = 1;
    const unsigned firstAddress = Opaque(reinterpret_cast<unsigned>(activity));
    void* const firstRegistry = reinterpret_cast<void*>(firstAddress != 0u
                                                        ? firstAddress + 0x10u : 0u);
    ActivityInterface::Initialize(&activity->activityInterface, firstRegistry);
    state.stage = 2;
    const unsigned secondAddress = Opaque(reinterpret_cast<unsigned>(activity));
    void* const secondRegistry = reinterpret_cast<void*>(secondAddress != 0u
                                                         ? secondAddress + 0x10u : 0u);
    RegisteredInterface* const listener = &activity->listener;
    listener->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    listener->registry = secondRegistry;
    static_cast<InterfaceRegistry*>(secondRegistry)->Insert(CodeAddress(0x00402820u), listener);
    listener->table = NFS_AT(registeredInterfaceBaseDispatch);
    state.stage = 3;
    PublishTables(activity);
    state.allocated = static_cast<ActivitySubscription*>(
        memory::FastMem::Global().Allocate(20u, nullptr));
    state.stage = 4;
    ActivitySubscription* const subscription = state.allocated;
    if (subscription != nullptr) {
        subscription->Initialize(listener);
    }
    activity->subscription = subscription;
    state.stage = -1;
}
void DestroyActivity(void* payload) {
    auto& state = *static_cast<Lifetime*>(payload);
    SimActivity* const activity = state.activity;
    PublishTables(activity);
    ActivitySubscription* const subscription = activity->subscription;
    state.stage = 3;
    if (subscription != nullptr) {
        subscription->table->destroy(subscription, 1u);
        activity->subscription = nullptr;
    }
    RegisteredInterface* const listener = &activity->listener;
    listener->table = NFS_AT(sharedUnitAndBaseInterface, 4u);
    void* const registry = listener->registry;
    state.stage = 2;
    static_cast<InterfaceRegistry*>(registry)->Remove(listener);
    state.stage = 1;
    activity->activityInterface.Destroy();
    const unsigned inner = Opaque(reinterpret_cast<unsigned>(activity)) + 0x40u;
    RemoveRegistration(reinterpret_cast<void*>(inner));
    state.stage = -1;
    activity->object.Destroy();
}
}  // namespace
void ActivitySubscription::Initialize(RegisteredInterface* target) {
    table = reinterpret_cast<const ActivitySubscriptionTable*>(
        NFS_AT(attachmentObserverBaseDispatch));
    entries = containers::NodeList::CreateSentinel(sizeof(containers::RingValueNode));
    count = 0;
    listener = target;
}
SimActivity* SimActivity::Initialize(void* storage, unsigned kind) {
    auto* const activity = static_cast<SimActivity*>(storage);
    Lifetime state{activity, kind, true};
    platform::RunWithRuntimeCleanup(ConstructActivity, ReleaseRemaining, &state);
    return activity;
}
void SimActivity::Destroy() {
    Lifetime state{this, 0, false};
    platform::RunWithRuntimeCleanup(DestroyActivity, ReleaseRemaining, &state);
}
void NFS_THISCALL SimActivity::ReleaseStorage(void* storage) {
    static_cast<SimActivity*>(storage)->Destroy();
}

// 0x006F95E0: native callers supply four-byte stack alignment.
__attribute__((force_align_arg_pointer))
void* NFS_THISCALL SimActivity::Delete(void* storage, unsigned flags) {
    SimActivity::ReleaseStorage(storage);
    if ((flags & 1) != 0 && storage != nullptr) {
        memory::FastMemFree(memory::kFastMem, storage, 0x48, nullptr);
    }
    return storage;
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f95e0, nfs::sim::SimActivity::Delete);
NFS_DIAGNOSTIC_CODE(0x006f95e0, nfs::sim::SimActivity::Delete);
