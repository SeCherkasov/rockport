#include "game/input/devices/response_curve.h"
#include "game/input/devices/device_state.h"
#include "game/input/diagnostics/input_diagnostics.h"

#include "game/input/controller.h"
#include "game/input/feedback/force_feedback_channels.h"
#include "platform/input.h"
#include "core/fill.h"
#include "core/original.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

#include <bit>

namespace nfs::input {

void* volatile& DevicePollingState::Device(int channel) {
    const unsigned address = reinterpret_cast<unsigned>(this) +
        offsetof(DevicePollingState, devices) + static_cast<unsigned>(channel) * 4u;
    return *reinterpret_cast<void* volatile*>(address);
}

void* const volatile& DevicePollingState::Axis(int channel) const {
    const unsigned address = reinterpret_cast<unsigned>(this) +
        offsetof(DevicePollingState, axes) + static_cast<unsigned>(channel) * 4u;
    return *reinterpret_cast<void* const volatile*>(address);
}

volatile int& DevicePollingState::ForceStarted(int channel) {
    const unsigned address = reinterpret_cast<unsigned>(this) +
        offsetof(DevicePollingState, forceStarted) + static_cast<unsigned>(channel) * 4u;
    return *reinterpret_cast<volatile int*>(address);
}

int DevicePollingState::PollChannel(int channel) {
    void* device = Device(channel);
    if (device == nullptr) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFDA0)), channel);
        return 0;
    }

    if (::nfs::platform::input::PollDevice(device) < 0) {
        device = Device(channel);
        if (::nfs::platform::input::AcquireDevice(device) < 0) {
            return 0;
        }
        device = Device(channel);
        const long started =
            ::nfs::platform::input::SendForceFeedbackCommand(device, 0x10u);
        if (started < 0) {
            // Preserve the existing one-argument native logging boundary.
            ::nfs::input::InputDiagnostics::WriteDebugLine(
                reinterpret_cast<const char*>(NFS_AT(rdata_008AFD64)));
            ForceStarted(channel) = 0;
            return static_cast<int>(started);
        }
        ForceStarted(channel) = 1;
        return 0;
    }

    if (ForceStarted(channel) == 0 && Axis(channel) != nullptr) {
        void* const actuated = Device(channel);
        const long started =
            ::nfs::platform::input::SendForceFeedbackCommand(actuated, 0x10u);
        if (started < 0) {
            ::nfs::input::InputDiagnostics::WriteDebugLine(
                reinterpret_cast<const char*>(NFS_AT(rdata_008AFD64)));
            ForceStarted(channel) = 0;
            return static_cast<int>(started);
        }
        ForceStarted(channel) = 1;
    }

    const unsigned frameAddress = reinterpret_cast<unsigned>(this) +
        static_cast<unsigned>(channel) * sizeof(DeviceStateFrame);
    void* const frame = reinterpret_cast<void*>(frameAddress);
    ::nfs::CopyWords(reinterpret_cast<void*>(frameAddress +
                        offsetof(DevicePollingState, previous)), frame, 0x44u);

    void* const reader = Device(channel);
    const long read =
        ::nfs::platform::input::ReadDeviceState(reader, 0x110u, frame);
    controller::ProcessDeviceState(0x110, frame, read >= 0, true);
    if (read >= 0) {
        return 0;
    }
    ::nfs::input::InputDiagnostics::WriteDebugLine(
        reinterpret_cast<const char*>(NFS_AT(rdata_008AFD18)), channel);
    if (static_cast<unsigned long>(read) == 0x8007001eu) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFCF0)), channel);
        Device(channel) = nullptr;
    }
    return static_cast<int>(read);
}

void DevicePollingState::ReleaseDevices() {
    for (int channel = 0; channel < 2; ++channel) {
        void* const device = Device(channel);
        if (device == nullptr) {
            continue;
        }
        ::nfs::platform::input::UnacquireDevice(device);
        void* const again = Device(channel);
        if (again == nullptr) {
            continue;
        }
        ::nfs::platform::input::ReleaseDevice(again);
        Device(channel) = nullptr;
    }
    auto& driver = DeviceEnumeration::VolatileDriverSlot();
    void* const input = driver;
    if (input != nullptr) {
        ::nfs::platform::input::ReleaseDriver(input);
        driver = nullptr;
    }
}

unsigned* SteeringDeviceState::DeviceWordSlot(int channel) {
    const unsigned address = reinterpret_cast<unsigned>(this) +
        offsetof(SteeringDeviceState, polling) +
        offsetof(DevicePollingState, devices) + static_cast<unsigned>(channel) * 4u;
    return reinterpret_cast<unsigned*>(address);
}

void SteeringDeviceState::Poll() {
    for (int channel = 0; channel < 2; ++channel) {
        if (polling.Device(channel) != nullptr) {
            polling.PollChannel(channel);
        }
    }
    ::nfs::CopyWords(published, polling.current, 0x88u);
}

void SteeringDeviceState::ResetForceFeedback(int channel) {
    if (polling.Axis(channel) == nullptr) {
        return;
    }
    reinterpret_cast<ForceFeedbackChannels*>(this)->Dispatch(channel, 2u);
}

unsigned SteeringDeviceState::SetGain(int channel, unsigned percent) {
    if (polling.Axis(channel) == nullptr) {
        return static_cast<unsigned>(channel);
    }
    // Keep the accepted saved-HRESULT port boundary, including its raw bits.
    return std::bit_cast<unsigned>(
        ForceEffectBank::SetDeviceGain(DeviceWordSlot(channel), percent));
}

unsigned SteeringDeviceState::GainPercent(int channel) {
    if (polling.Axis(channel) == nullptr) {
        return 0u;
    }
    return ForceEffectBank::DeviceGainPercent(DeviceWordSlot(channel));
}

void SteeringDeviceState::SetResponseCurve(int channel, int weight) {
    PublishDeviceResponseCurve(polling.responseCurves, responseCurves, channel, weight);
}

void SteeringDeviceState::ShutdownEffects() {
    for (int channel = 0; channel < 2; ++channel) {
        unsigned* const claimed = DeviceWordSlot(channel);
        if (*reinterpret_cast<const volatile unsigned*>(claimed) == 0u) {
            continue;
        }
        if (ForceEffectBank::DeviceGainPercent(claimed) != 100u) {
            ForceEffectBank::SetDeviceGain(claimed, 100u);
        }
    }
    effectBanks[2].Release();
    effectBanks[3].Release();
    effectBanks[4].Release();
    effectBanks[1].Release();
    polling.ReleaseDevices();
}

}  // namespace nfs::input
