#include "game/init/input_device_service.h"

#include "core/hook.h"
#include "game/input/devices/device_runtime_slots.h"
#include "game/input/devices/steering_device.h"
#include "game/input/feedback/force_feedback_channels.h"

namespace nfs::frontend {
void* AcquireSharedRecord_634370();
}

namespace nfs::init {
namespace {

input::SteeringDevice* CurrentDevice() {
    return input::ActiveSteeringDevice();
}

input::ForceFeedbackChannels* CurrentFeedback() {
    return reinterpret_cast<input::ForceFeedbackChannels*>(CurrentDevice());
}

using ReadyMethod = bool NFS_THISCALL(void* self);

struct DeviceTable {
    void* unk_00;
    void* unk_04;
    ReadyMethod* ready;
};

struct __attribute__((may_alias)) DirectoryDevice {
    DeviceTable* table;
};

// Only the count and trailing device-pointer array are established here.
struct __attribute__((may_alias)) DeviceDirectory {
    unsigned unk_00;
    int count;

    DirectoryDevice* Device(int channel) const {
        const unsigned address = reinterpret_cast<unsigned>(this) + 8u +
            static_cast<unsigned>(channel) * 4u;
        return *reinterpret_cast<DirectoryDevice* const volatile*>(address);
    }
};

static_assert(offsetof(DeviceTable, ready) == 8);
static_assert(offsetof(DeviceDirectory, count) == 4);

DeviceDirectory* AcquireDirectory() {
    return static_cast<DeviceDirectory*>(frontend::AcquireSharedRecord_634370());
}

}  // namespace

void InputChannelAdapter::RestoreFeedback() {
    int heldChannel = channel;
    // Native ESI is captured before the first provider and is not an alias of
    // the adapter field or an incoming caller cell during later callbacks.
    asm volatile("" : "+r"(heldChannel));
    if (!InputDeviceService::HasDevice(heldChannel)) {
        return;
    }

    // The accepted bank layout is 0x80 bytes per bank. Native 6E1390 stops
    // bank +47A8/effect 0; 6E1520 stops bank +4828/effect 3.
    CurrentFeedback()->StopBankEffectIfPlaying(heldChannel, 2u, 0);
    CurrentFeedback()->StopBankEffectIfPlaying(heldChannel, 3u, 3);
    CurrentDevice()->state.ResetForceFeedback(heldChannel);
    CurrentFeedback()->Resume(heldChannel);
    CurrentFeedback()->StopAndServe(heldChannel);
    CurrentFeedback()->ApplyCondition(heldChannel, 0, 200, 200);
}

void InputDeviceService::Poll() {
    input::SteeringDevice* const device = CurrentDevice();
    if (device != nullptr) {
        device->state.Poll();
    }
}

bool InputDeviceService::HasDevice(int channel) {
    return CurrentDevice()->HasDevice(static_cast<unsigned>(channel));
}

bool InputDeviceService::IsReady(int channel) {
    if (channel < 0) {
        return false;
    }
    int heldChannel = channel;
    asm volatile("" : "+r"(heldChannel));
    if (heldChannel >= AcquireDirectory()->count) {
        return false;
    }
    // The second acquisition is required even after the first count check.
    DirectoryDevice* const device = AcquireDirectory()->Device(heldChannel);
    if (device == nullptr) {
        return false;
    }
    return device->table->ready(device);
}

// Native table 8A7B9C slot 15 enters the feedback subobject at adapter +8.
void NFS_THISCALL RestoreAdapterFeedback(void* feedback) {
    auto* const adapter = reinterpret_cast<InputChannelAdapter*>(
        static_cast<unsigned char*>(feedback) - 8);
    adapter->RestoreFeedback();
}

}  // namespace nfs::init

NFS_BIND_CODE(0x00628800, nfs::init::RestoreAdapterFeedback);
NFS_DIAGNOSTIC_CODE(0x00628800, nfs::init::RestoreAdapterFeedback);
NFS_BIND_CODE(0x00628DE0, nfs::init::InputDeviceService::Poll);
NFS_DIAGNOSTIC_CODE(0x00628DE0, nfs::init::InputDeviceService::Poll);
NFS_BIND_CODE(0x00628E70, nfs::init::InputDeviceService::HasDevice);
NFS_DIAGNOSTIC_CODE(0x00628E70, nfs::init::InputDeviceService::HasDevice);
NFS_BIND_CODE(0x00634420, nfs::init::InputDeviceService::IsReady);
NFS_DIAGNOSTIC_CODE(0x00634420, nfs::init::InputDeviceService::IsReady);
