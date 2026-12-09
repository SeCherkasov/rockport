#include "game/sim/system.h"
#include "game/sim/interface_index.h"
#include "game/sim/player/player_controls.h"
#include "game/message/queues/actionqueue.h"
#include "game/message/queues/registry.h"
#include "platform/runtime_cleanup.h"
#include "core/hook.h"
#include "core/original.h"

namespace nfs::attrib {
struct Attrib_Gen_controller_controller;
template<class T> CollectionHandle* NFS_THISCALL HandleBindByKey(
    CollectionHandle*, unsigned, unsigned, void*);
}

namespace nfs::sim {
namespace {
// One eligible action queue temporarily owns a controller configuration handle.
// Its cleanup credit starts only after reading the permitted-transition byte.
struct ActionQueuePauseTransition {
    attrib::CollectionHandle handle;
    message::ActionQueue* actions;
    unsigned char paused;
    volatile bool armed = false;

    static void Apply(void* payload) {
        auto& state = *static_cast<ActionQueuePauseTransition*>(payload);
        attrib::HandleBindByKey<attrib::Attrib_Gen_controller_controller>(
            &state.handle, state.actions->configurationKey, 0, nullptr);
        // Keep the configuration read before arming, including the false arm.
        const unsigned char allowed =
            *reinterpret_cast<unsigned char*>(state.handle.base + 4u);
        state.armed = true;
        if (allowed != 0) state.actions->SetEnabled(state.paused == 0);
        state.armed = false;
        attrib::HandleRelease(&state.handle);
    }

    static void ReleaseOnFailure(void* payload) {
        auto& state = *static_cast<ActionQueuePauseTransition*>(payload);
        if (state.armed) {
            state.armed = false;
            attrib::HandleRelease(&state.handle);
        }
    }

    static void ApplyToRegistry(unsigned char paused) {
        auto& registry = message::ActionQueueRegistry::Current();
        for (unsigned index = 0; index < registry.Count(); ++index) {
            message::ActionQueue* const actions = registry.Begin()[index];
            // Native eligibility compares the signed-positive state with paused.
            if (static_cast<unsigned char>(static_cast<int>(actions->enabled) > 0) != paused) continue;
            ActionQueuePauseTransition operation;
            operation.actions = actions;
            operation.paused = paused;
            platform::RunWithRuntimeCleanup(Apply, ReleaseOnFailure, &operation);
        }
    }
};
}  // namespace

void SimSystem::PauseInput(unsigned char paused) {
    if (inputPaused == paused) return;
    inputPaused = paused;
    if (paused != 0) {
        InterfaceIndex::Registered(1u).VisitSnapshot(
            &PlayerControls::PauseFeedbackStorage);
    }
    ActionQueuePauseTransition::ApplyToRegistry(paused);
    InterfaceIndex::Registered(1u).VisitSnapshot(
        &PlayerControls::ClearVehicleInputStorage);
}

void NFS_THISCALL SimSystem_PauseInput(void* self, unsigned char paused) {
    static_cast<SimSystem*>(self)->PauseInput(paused);
}
}  // namespace nfs::sim

NFS_BIND_CODE(0x006f0f80, nfs::sim::SimSystem_PauseInput);
NFS_DIAGNOSTIC_CODE(0x006f0f80, nfs::sim::SimSystem_PauseInput);
