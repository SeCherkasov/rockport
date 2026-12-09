#if defined(__x86_64__)
#include "game/sim/system.h"
#include <bit>
#include <cstdint>
namespace nfs::sim {
void SimSystem::UpdateController() {
    if (controller != nullptr) {
        auto* const clock = static_cast<NativeTimePolicy*>(controller->find(controller, 0x006e8280u));
        if (clock != nullptr) {
            timeScale = static_cast<float>(clock->scale(clock, baseStepBits,
                                                       std::bit_cast<unsigned>(timeScale)));
        }
        // Scale may replace controller, Find, policy, or service bindings.
        auto* const control = static_cast<NativeModePolicy*>(controller->find(controller, 0x006200e0u));
        if (control != nullptr) {
            const int selected = control->select(control, mode);
            if (selected != mode) mode = selected;
            const unsigned pause = control->paused(control);
            PauseInput(static_cast<unsigned char>(pause));
        }
    } else {
        timeScale = 1.0f;
        mode = 0;
    }
}
void SimSystem::ReleaseController() {
    NativeSystemController* const owned = controller;
    if (owned != nullptr) {
        owned->release(owned);
        controller = nullptr;
    }
}
void SimSystem::FetchCameras() { services->fetchCameras(*this); }
void SimSystem::PauseInput(unsigned char paused) {
    if (inputPaused == paused) return;
    inputPaused = paused;
    services->pauseInput(*this, paused);
}
void SimSystem::ExecuteDynamics(void* const volatile& subject) {
    FetchCameras();
    const unsigned bits = static_cast<unsigned>(reinterpret_cast<std::uintptr_t>(subject));
    services->simpleDynamics(bits);
    services->beginDynamics();
    services->dynamics(bits);
    services->trackTargets();
}
void SimSystem::ExecuteWorld(unsigned bits) {
    services->updateTriggers(bits);
    services->updateGrids();
    services->advanceSequencers(bits);
    services->updateWorldInterfaces();
}
void SimSystem::ExecuteModels(unsigned bits) { services->updateModels(bits); }
void SimSystem::FinishDynamics() { services->endDynamics(); }
}  // namespace nfs::sim
#else
#include "game/world/triggers/world_publication.h"
#include "game/sim/system.h"
#include "game/sim/interface_index.h"
#include "game/car/render/imodel.h"
#include "game/car/physics/rigidbody.h"
#include "game/car/physics/simplerigidbody.h"
#include "game/ai/targets/target.h"
#include "game/message/sequencer/event_sequencer.h"
#include "game/world/triggers/wtriggermanager.h"
#include "game/world/spatial/managed_grid_updates.h"
#include "core/opaque.h"
#include "core/original_data/shared/objects.h"
#include "game/sim/original_data/objects.h"

namespace nfs::sim {
// Accepted 6e8ac0 visitor: cdecl one word -> slot10 thiscall, no stack words.
void Update_6e8ac0(void* object);
namespace {
template<class T> T& Global(unsigned address) { return *reinterpret_cast<T*>(address); }
struct __attribute__((may_alias)) TimePolicy {
    struct __attribute__((may_alias)) Table {
        void* unk_00;
        using Scale = long double NFS_THISCALL(TimePolicy*, unsigned, unsigned);
        Scale* volatile scale;
    };
    Table* volatile table;
};
struct __attribute__((may_alias)) ModePolicy {
    struct __attribute__((may_alias)) Table {
        void* unk_00;
        using Select = int NFS_THISCALL(ModePolicy*, int);
        Select* volatile select;
        using Paused = unsigned NFS_THISCALL(ModePolicy*);
        Paused* volatile paused;
    };
    Table* volatile table;
};
// A borrowed controller prefix; ownership stays with SimSystem.
struct __attribute__((may_alias)) SystemController {
    struct __attribute__((may_alias)) Table {
        void* unk_00;
        using Release = void* NFS_THISCALL(SystemController*);
        Release* volatile release;
    };
    Table* volatile table;
    InterfaceRegistry* volatile interfaces;
};
static_assert(offsetof(TimePolicy::Table, scale) == 4);
static_assert(offsetof(ModePolicy::Table, select) == 4);
static_assert(offsetof(ModePolicy::Table, paused) == 8);
static_assert(offsetof(SystemController::Table, release) == 4);
static_assert(offsetof(SystemController, interfaces) == 4);
}

void SimSystem::UpdateController() {
    if (controller != nullptr) {
        auto* const clock = static_cast<TimePolicy*>(
            static_cast<SystemController*>(controller)->interfaces->Find(
                CodeAddress(0x006e8280u)));
        if (clock != nullptr) {
            unsigned scaleBits;
            __builtin_memcpy(&scaleBits, &timeScale, sizeof(scaleBits));
            timeScale = static_cast<float>(clock->table->scale(clock, baseStepBits, scaleBits));
        }
        // The first callback may replace the controller or its registry.
        auto* const control = static_cast<ModePolicy*>(
            static_cast<SystemController*>(controller)->interfaces->Find(
                CodeAddress(0x006200e0u)));
        if (control != nullptr) {
            const int selectedMode = control->table->select(control, mode);
            if (selectedMode != mode) mode = selectedMode;
            // Fetch the table again after Select, as in 6f6d64..6f6d79.
            const unsigned pause = control->table->paused(control);
            PauseInput(static_cast<unsigned char>(pause));
        }
    } else {
        timeScale = 1.0f;
        mode = 0;
    }
}

void SimSystem::ReleaseController() {
    auto* const owned = static_cast<SystemController*>(controller);
    if (owned != nullptr) {
        owned->table->release(owned);
        controller = nullptr;
    }
}

void SimSystem::ExecuteDynamics(void* const volatile& subject) {
    FetchCameras();
    Keep(*reinterpret_cast<void**>(NFS_AT(bss_00988DF0)));
    // Native 6f0ec4 reads the physical input only after the camera callbacks.
    const unsigned amountBits = reinterpret_cast<unsigned>(subject);
    car::SimpleRigidBody::SimulateAllEncoded(amountBits);
    Keep(*reinterpret_cast<void**>(NFS_AT(bss_00988DF0)));
    car::RigidBody::BeginSimulationStep();
    car::RigidBody::SimulateAllEncoded(amountBits);
    ai::AITarget::TrackAll();
}

void SimSystem::ExecuteWorld(unsigned amountBits) {
    static_cast<world::WTriggerManager*>(NFS_OBJ(publishedWorldTriggerManager))->UpdateEncoded(amountBits);
    world::ManagedGridUpdates::UpdateAll();
    message::EventSequencerRegistry::AdvanceEncoded(amountBits);
    InterfaceIndex::Registered(4u).VisitSnapshot(&Update_6e8ac0);
}

void SimSystem::ExecuteModels(unsigned amountBits) {
    car::IModel::UpdateAllEncoded(amountBits);
}

void SimSystem::FinishDynamics() {
    car::RigidBody::EndSimulationStep();
}
}
#endif
