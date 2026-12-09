#include "game/attrib/collections/shared_surface_storage.h"
#include "game/car/legacy/tirestate.h"
#include "game/car/original_data/objects.h"
#include "game/containers/linked_list.h"
#include "game/runtime/exit_registry.h"
#include "game/world/effects/skid_maker.h"
#include "game/car/effects/car_wheel_effects.h"
#include "game/world/legacy/wworldpos.h"
#include "game/render/particles/emittergroup.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original_data/shared/objects.h"
#include "game/attrib/collections/collection_handle.h"

namespace nfs::car {
namespace {
template <class T>
T& At(void* base, unsigned offset) {
    return *reinterpret_cast<T*>(static_cast<unsigned char*>(base) + offset);
}
template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
containers::RingLinks* TireStateRegistry() {
    return reinterpret_cast<containers::RingLinks*>(NFS_AT(tireStateRegistry));
}
__attribute__((force_align_arg_pointer, no_icf, optimize("no-optimize-sibling-calls")))
void NFS_THISCALL DrainTireStates(void* storage) {
    static_cast<containers::RingLinks*>(storage)->ClearDestroying(&TireState::Destroy, 0xf0u);
}
void ReleaseTireStates() { DrainTireStates(TireStateRegistry()); }
int InitializeTireStates() {
    containers::RingLinks::InitializeSentinel(TireStateRegistry());
    return runtime::ExitRegistry::RegisterAtExit(&ReleaseTireStates);
}

using SeedFn = world::Construct_449320Fn;
// Normal path retains its established ignored-word call profile.
// Exact native unwind targets: 738C30 is the accepted conditional emitter
// callback entry; 4690B0 releases a handle; 736B50 returns an ignored pointer.
using EffectCleanupFn = void NFS_THISCALL(void*);
using HandleCleanupFn = void NFS_THISCALL(void*);
}

struct TireState::Lifetime {
    TireState* const owner;
    volatile int state = -1;
};

// Both exact native unwind maps have these five actions and toState=state-1.
// Normal construction commits by disarming the credit; normal destruction
// retires each subobject before calling its normal release boundary.
void TireState::ReleaseOne(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    const int state = lifetime.state;
    lifetime.state = state - 1;
    auto* const owner = lifetime.owner;
    switch (state) {
    case 4:
        CodeAt<EffectCleanupFn>(0x00738c30u)(&owner->field_cc);
        break;
    case 3:
        CodeAt<EffectCleanupFn>(0x00738c30u)(&owner->field_b4);
        break;
    case 2:
        CodeAt<EffectCleanupFn>(0x00738c30u)(&owner->field_9c);
        break;
    case 1:
        CodeAt<HandleCleanupFn>(0x004690b0u)(&owner->field_88);
        break;
    case 0:
        world::SkidMaker::StopSkid(&owner->field_5c);
        break;
    }
}

void TireState::UnwindLifetime(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    if (lifetime.state < 0) return;
    // Each action runs under a fresh cleanup scope so remaining credits are
    // processed even if that action throws, as in CarRenderConn destruction.
    platform::RunWithRuntimeCleanup(ReleaseOne, UnwindLifetime, payload);
}

void TireState::ConstructBody(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    void* const self = lifetime.owner;
    auto* const tireState = static_cast<::nfs::car::TireState*>(self);
    ::nfs::Named<SeedFn>(&::nfs::world::Construct_449320)(&tireState->field_20,
                                       0x3ccccccdu);

    tireState->field_5c = 0u;
    lifetime.state = 0;
    reinterpret_cast<attrib::CollectionHandle*>(&tireState->field_88)
        ->InitializeDefaultSurface();

    tireState->field_9c = 0;
    tireState->field_a0 = 0u;
    tireState->field_a4 = 0u;
    tireState->field_a8 = 0u;
    tireState->field_ac = 0u;
    tireState->field_b0 = 0u;
    tireState->field_b4 = 0;
    tireState->field_b8 = 0u;
    tireState->field_bc = 0u;
    tireState->field_c0 = 0u;
    tireState->field_c4 = 0u;
    tireState->field_c8 = 0u;
    tireState->field_cc = 0;
    tireState->field_d0 = 0u;
    tireState->field_d4 = 0u;
    tireState->field_d8 = 0u;
    tireState->field_dc = 0u;
    tireState->field_e0 = 0u;
    tireState->field_80 = 0u;
    tireState->field_10 = 0u;
    tireState->field_14 = 0u;
    tireState->field_18 = 0u;
    tireState->field_1c = 0u;
    tireState->field_60 = 0u;
    At<unsigned>(self, 0x64) = 0u;
    At<unsigned>(self, 0x68) = 0u;
    tireState->field_6c = 0u;
    lifetime.state = 4;
    tireState->field_70 = 0u;
    At<unsigned>(self, 0x74) = 0u;
    At<unsigned>(self, 0x78) = 0u;
    tireState->field_7c = 0u;

    car::RefreshCarWheelSurface(static_cast<car::CarWheelEffects*>(self),
        reinterpret_cast<attrib::CollectionHandle*>(::nfs::attrib::SharedSurfaceHandleAddress()));

    tireState->field_84 = 0;
    tireState->field_85 = 0;

    void* const tail = NFS_OBJ(tireStateRegistry, .previous);
    At<void*>(tail, 0x0) = self;
    NFS_OBJ(tireStateRegistry, .previous) = self;
    tireState->field_4 = tail;
    tireState->field_0 = NFS_AT(tireStateRegistry);
    lifetime.state = -1;
}

void TireState::DestroyBody(void* payload) {
    auto& lifetime = *static_cast<Lifetime*>(payload);
    void* const self = lifetime.owner;
    unsigned char* const at = static_cast<unsigned char*>(self);
    lifetime.state = 4;
    world::SkidMaker::StopSkid(at + 0x5c);
    void* const prev = At<void*>(at, 0x4);
    void* const next = At<void*>(at, 0x0);
    At<void*>(prev, 0x0) = next;
    At<void*>(next, 0x4) = prev;
    auto* const base = reinterpret_cast<render::EmitterGroup*>(At<void*>(at, 0xd4));
    lifetime.state = 3;
    if (base != nullptr) {
        base->ClearCompletionCallback();
    }
    auto* const middle = reinterpret_cast<render::EmitterGroup*>(At<void*>(at, 0xbc));
    lifetime.state = 2;
    if (middle != nullptr) {
        middle->ClearCompletionCallback();
    }
    auto* const upper = reinterpret_cast<render::EmitterGroup*>(At<void*>(at, 0xa4));
    lifetime.state = 1;
    if (upper != nullptr) {
        upper->ClearCompletionCallback();
    }
    lifetime.state = 0;
    ::nfs::attrib::HandleRelease(reinterpret_cast<::nfs::attrib::CollectionHandle*>(at + 0x88));
    lifetime.state = -1;
    world::SkidMaker::StopSkid(at + 0x5c);
}

// Original7453A0: ECX=self, no stack words, full self reply. The native
// constructor activates only state0 before88 and state4 before70..7C/refresh.
__attribute__((force_align_arg_pointer))
TireState* NFS_THISCALL TireState::Initialize(void* storage) {
    auto* const owner = static_cast<TireState*>(storage);
    Lifetime lifetime{owner};
    platform::RunWithRuntimeCleanup(ConstructBody, UnwindLifetime, &lifetime);
    return owner;
}

// Original7454D0: the first stop is covered by state4. Callback arguments
// are held once per fresh slot, with the current action retired beforehand.
__attribute__((force_align_arg_pointer))
void NFS_THISCALL TireState::Destroy(void* storage) {
    Lifetime lifetime{static_cast<TireState*>(storage)};
    platform::RunWithRuntimeCleanup(DestroyBody, UnwindLifetime, &lifetime);
}
}  // namespace nfs::car

NFS_BIND_CODE(0x007453a0, nfs::car::TireState::Initialize);
NFS_DIAGNOSTIC_CODE(0x007453a0, nfs::car::TireState::Initialize);
NFS_BIND_CODE(0x007454d0, nfs::car::TireState::Destroy);
NFS_DIAGNOSTIC_CODE(0x007454d0, nfs::car::TireState::Destroy);

NFS_BIND_CODE(0x0074c7a0, nfs::car::DrainTireStates);
NFS_DIAGNOSTIC_CODE(0x0074c7a0, nfs::car::DrainTireStates);
NFS_BIND_CODE(0x0088b800, nfs::car::InitializeTireStates);
NFS_DIAGNOSTIC_CODE(0x0088b800, nfs::car::InitializeTireStates);
