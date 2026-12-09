#include "game/audio/vehicle/wheel_sound_controller.h"
#include "game/audio/vehicle/wheel_surface_handle.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/audio/original_data/objects.h"

namespace nfs::audio {
namespace {
struct WheelLifetime {
    WheelSoundController* controller;
    volatile int completed;
};

void ReleaseWheelSurface(void* payload) {
    auto& lifetime = *static_cast<WheelLifetime*>(payload);
    const int index = lifetime.completed - 1;
    lifetime.completed = index;
    lifetime.controller->surfaces[index].Release();
}

void UnwindWheel(void* payload) {
    auto& lifetime = *static_cast<WheelLifetime*>(payload);
    if (lifetime.completed > 0) {
        platform::RunWithRuntimeCleanup(ReleaseWheelSurface, UnwindWheel, payload);
    } else if (lifetime.completed == 0) {
        lifetime.completed = -1;
        lifetime.controller->base.vtable = NFS_AT(rdata_00896AF0);
        lifetime.controller->base.Destroy();
    }
}

void ConstructWheel(void* payload) {
    auto& lifetime = *static_cast<WheelLifetime*>(payload);
    auto& controller = *lifetime.controller;
    controller.base.Initialize();
    lifetime.completed = 0;
    controller.unk_24 = 0;
    controller.base.vtable = NFS_AT(rdata_00896AF0, 0x34);
    for (auto& surface : controller.surfaces) {
        wheel::InitializeSurface(surface);
        lifetime.completed = lifetime.completed + 1;
    }
    // Native 0x004bb365 publishes the second pair's flag first.
    static_cast<volatile WheelSoundController*>(&controller)->middlePairActive = 1;
    static_cast<volatile WheelSoundController*>(&controller)->endPairActive = 1;
    controller.InitializeEffects();
    lifetime.completed = -1;
}

void DestroyWheelSurfaces(void* payload) {
    for (int remaining = 4; remaining != 0; --remaining) ReleaseWheelSurface(payload);
}
}  // namespace

// 0x004bb2e0: only successfully constructed surfaces acquire cleanup credit.
WheelSoundController* WheelSoundController::Construct() {
    WheelLifetime lifetime{this, -1};
    platform::RunWithRuntimeCleanup(ConstructWheel, UnwindWheel, &lifetime);
    return this;
}

// 0x004b3390: saved surfaces, current surfaces, then the sound controller base.
void WheelSoundController::Destroy() {
    base.vtable = NFS_AT(rdata_00896AF0, 0x34);
    WheelLifetime lifetime{this, 4};
    platform::RunWithRuntimeCleanup(DestroyWheelSurfaces, UnwindWheel, &lifetime);
}
}  // namespace nfs::audio
