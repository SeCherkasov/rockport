#include "game/memory/runtime_memory.h"
#include "game/input/devices/steering_device.h"
#include "game/input/devices/device_runtime_slots.h"

#include "game/input/feedback/force_feedback_channels.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {


struct DeviceAllocation {
    SteeringDevice* volatile block = nullptr;
    volatile bool armed = false;
};

void ReleaseFailedDevice(void* payload) {
    auto& allocation = *static_cast<DeviceAllocation*>(payload);
    if (allocation.armed) {
        SteeringDevice* const block = allocation.block;
        allocation.armed = false;
        ::nfs::memory::runtime::Release(block);
    }
}

void CreateDevice(void* payload) {
    auto& allocation = *static_cast<DeviceAllocation*>(payload);
    auto* const block = static_cast<SteeringDevice*>(
        ::nfs::memory::runtime::Allocate(sizeof(SteeringDevice)));
    allocation.block = block;
    allocation.armed = true;
    if (block != nullptr) {
        void* const window =
            *reinterpret_cast<void* volatile*>(NFS_AT(bss_00982BF4));
        block->Initialize(window);
    }
    allocation.armed = false;
    ActiveSteeringDevice() = block;
    block->state.Poll();
    for (int channel = 0; channel < 2; ++channel) {
        if (ActiveSteeringDevice()->HasDevice(static_cast<unsigned>(channel))) {
            reinterpret_cast<ForceFeedbackChannels*>(ActiveSteeringDevice())->
                ApplyCondition(channel, 0, 0xb4, 0xb4);
        }
    }
}

}  // namespace

void SteeringDevice::EnsureCreated() {
    if (ActiveSteeringDevice() != nullptr) {
        return;
    }
    DeviceAllocation allocation;
    platform::RunWithRuntimeCleanup(
        CreateDevice, ReleaseFailedDevice, &allocation);
}

}  // namespace nfs::input
