#include "game/input/devices/steering_device.h"
#include "game/input/diagnostics/input_diagnostics.h"

#include "game/input/feedback/force_feedback_channels.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/input/original_data/objects.h"

namespace nfs::input {
namespace {

struct DeviceCleanup {
    SteeringDevice* device;
    void* window;
    volatile int stage;
};

void ReleaseNextCredit(void* payload) {
    auto& cleanup = *static_cast<DeviceCleanup*>(payload);
    const int stage = cleanup.stage;
    cleanup.stage = stage - 1;
    if (stage == 0) {
        cleanup.device->state.polling.ReleaseDevices();
    } else {
        cleanup.device->state.effectBanks[stage - 1].Release();
    }
}

void ReleaseRemainingCredits(void* payload) {
    auto& cleanup = *static_cast<DeviceCleanup*>(payload);
    if (cleanup.stage >= 0) {
        // The remaining credits also run if the current release throws.
        platform::RunWithRuntimeCleanup(
            ReleaseNextCredit, ReleaseRemainingCredits, payload);
    }
}

void InitializeDevice(void* payload) {
    auto& cleanup = *static_cast<DeviceCleanup*>(payload);
    SteeringDevice* const device = cleanup.device;
    device->state.polling.Initialize();
    cleanup.stage = 0;

    for (ForceEffectBank& bank : device->state.effectBanks) {
        auto* const fields = static_cast<volatile ForceEffectBank*>(&bank);
        for (unsigned channel = 0; channel < 2; ++channel) {
            for (unsigned effect = 0; effect < 8; ++effect) {
                fields->started[channel][effect] = 0;
                fields->effects[channel][effect] = nullptr;
            }
        }
    }
    // Native construction jumps directly from the polling credit to all
    // five bank credits after the interleaved bank stores have completed.
    cleanup.stage = 5;
    auto* const channels = reinterpret_cast<ForceFeedbackChannels*>(device);
    channels->Reset();
    device->OpenChannels(cleanup.window);
    channels->BuildHeadingScale();
    ::nfs::input::InputDiagnostics::WriteDebugLine(
        reinterpret_cast<const char*>(NFS_AT(rdata_008B0024)));
    cleanup.stage = -1;
}

void DestroyDevice(void* payload) {
    auto& cleanup = *static_cast<DeviceCleanup*>(payload);
    cleanup.device->state.ShutdownEffects();
    ReleaseRemainingCredits(payload);
}

}  // namespace

void SteeringDevice::Initialize(void* window) {
    DeviceCleanup cleanup{this, window, -1};
    platform::RunWithRuntimeCleanup(
        InitializeDevice, ReleaseRemainingCredits, &cleanup);
}

void SteeringDevice::Destroy() {
    DeviceCleanup cleanup{this, nullptr, 5};
    platform::RunWithRuntimeCleanup(
        DestroyDevice, ReleaseRemainingCredits, &cleanup);
}

}  // namespace nfs::input
