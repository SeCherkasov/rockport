#include "game/input/devices/steering_device.h"
#include "game/input/devices/device_classification.h"
#include "game/input/devices/device_enumeration_callbacks.h"
#include "game/input/diagnostics/input_diagnostics.h"

#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/input.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {

namespace {

using Word __attribute__((may_alias)) = unsigned;

volatile Word& ResetWord(void* object, unsigned offset) {
    const unsigned address = reinterpret_cast<unsigned>(object) + offset;
    return *reinterpret_cast<volatile Word*>(address);
}

const void* AxisRangeCallback() {
    return reinterpret_cast<const void*>(&OnEnumeratedAxis);
}

void* volatile& EnumeratedDevice(unsigned channel) {
    return DeviceEnumeration::EnumeratedDevices()[channel];
}

}  // namespace

void DevicePollingState::Reset() {
    void* volatile* const devices = ::nfs::Opaque(DeviceEnumeration::EnumeratedDevices());
    auto* const fields = static_cast<volatile DevicePollingState*>(this);
    for (unsigned channel = 0; channel < 2; ++channel) {
        const unsigned step = channel * 4u;
        fields->devices[channel] = nullptr;
        devices[channel] = nullptr;
        fields->forceStarted[channel] = 0;
        fields->axes[channel] = nullptr;
        DeviceEnumeration::ForceAxisCount(channel) = 0;
        ResetWord(this, 0x2220u + step) = 0;
        DeviceEnumeration::JoystickClass(channel) = 0;
        ResetWord(this, 0x2228u + step) = 0;
        device_classification::Driving(channel) = 0;
        ResetWord(this, 0x2230u + step) = 0;
        device_classification::Gamepad(channel) = 0;
        ResetWord(this, 0x2238u + step) = 0;
        ResetWord(this, 0x2240u + step) = 0;
    }
    ::nfs::ZeroWordsBlock(current, 0x88u);
    ::nfs::ZeroWordsBlock(previous, 0x88u);
    ::nfs::ZeroWordsBlock(responseCurves, 0x800u);
}

int DevicePollingState::Rebind() {
    DeviceEnumeration::OpenDriver();
    return BindForceFeedback();
}

void DevicePollingState::Initialize() {
    Reset();
    Rebind();
}

int DevicePollingState::ConfigureAxisRanges(int channel) {
    void* const device = EnumeratedDevice(static_cast<unsigned>(channel));
    if (device == nullptr) {
        return 0;
    }
    const long result = ::nfs::platform::input::EnumerateObjects(
        device, AxisRangeCallback(), device, 0u);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFFA4)), channel);
        return static_cast<int>(result);
    }
    Device(channel) = EnumeratedDevice(static_cast<unsigned>(channel));
    return 0;
}

bool SteeringDevice::HasDevice(unsigned channel) const {
    const unsigned address = reinterpret_cast<unsigned>(this) +
        offsetof(SteeringDeviceState, polling) +
        offsetof(DevicePollingState, devices) + channel * 4u;
    return *reinterpret_cast<void* const volatile*>(address) != nullptr;
}

void SteeringDevice::OpenChannels(void* window) {
    DeviceEnumeration::Configure(window);
    for (int channel = 0; channel < 2; ++channel) {
        void* volatile& claimed = state.polling.Device(channel);
        if (claimed == nullptr) {
            continue;
        }
        void* const device = EnumeratedDevice(static_cast<unsigned>(channel));
        if (device == nullptr) {
            continue;
        }
        if (::nfs::platform::input::EnumerateObjects(
                device, AxisRangeCallback(), device, 0u) < 0) {
            ::nfs::input::InputDiagnostics::WriteDebugLine(
                reinterpret_cast<const char*>(NFS_AT(rdata_008AFFA4)), channel);
            continue;
        }
        claimed = EnumeratedDevice(static_cast<unsigned>(channel));
    }
}

}  // namespace nfs::input
