#include "game/input/devices/device_binding.h"
#include "game/input/diagnostics/driver_message_names.h"
#include "game/input/devices/device_classification.h"
#include "game/input/diagnostics/input_diagnostics.h"

#include "core/opaque.h"
#include "core/original.h"
#include "game/input/devices/native_device_formats.h"
#include "platform/input.h"
#include "platform/threads.h"
#include "game/ai/original_data/objects.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
constinit void* DeviceEnumeration::enumeratedDevices_[2]{};

namespace {

struct ForceFeedbackEnumerationState {
    unsigned axisCount[2];
    unsigned joystickClass[2];
};

constinit volatile ForceFeedbackEnumerationState forceFeedbackState{};

}  // namespace

volatile unsigned& DeviceEnumeration::ForceAxisCount(unsigned channel) {
    return forceFeedbackState.axisCount[channel];
}

volatile unsigned& DeviceEnumeration::JoystickClass(unsigned channel) {
    return forceFeedbackState.joystickClass[channel];
}

int DeviceEnumeration::OpenDriver() {
    void* const module = ::nfs::platform::ModuleHandle(nullptr);
    const int result = ::nfs::platform::input::OpenDriver(
        module, 0x800u,
        reinterpret_cast<const void*>(NFS_AT(rdata_008C0646, 0x16)),
        &DriverSlot(), nullptr);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            ::nfs::input::diagnostic_text::DirectInputCreationFailed());
        return result;
    }
    return 0;
}

unsigned DeviceEnumeration::OpenEnumeratedDevice(
    const DeviceInstance* instance) {
    DevicePropertyDword autocentre;
    autocentre.header.size = 0x14u;
    autocentre.header.headerSize = 0x10u;
    autocentre.header.object = 0u;
    autocentre.header.how = 0u;
    autocentre.value = 0u;

    void* volatile* const devices = ::nfs::Opaque(EnumeratedDevices());
    unsigned channel = 0;
    while (devices[channel] != nullptr) {
        ++channel;
        if (channel >= 2u) {
            return 1u;
        }
    }

    void* const driver = VolatileDriverSlot();
    if (::nfs::platform::input::CreateDevice(
            driver, &instance->instanceId,
            const_cast<void**>(&devices[channel]), nullptr) < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFC10)), channel);
        return 1u;
    }

    const unsigned char type =
        *reinterpret_cast<const volatile unsigned char*>(&instance->type);
    switch (type) {
        case 0x14:
            JoystickClass(channel) = 1u;
            break;
        case 0x15:
            device_classification::Gamepad(channel) = 1u;
            break;
        case 0x16:
            device_classification::Driving(channel) = 1u;
            break;
        default:
            break;
    }

    void* const device = devices[channel];
    if (::nfs::platform::input::SetDeviceProperty(
            device, reinterpret_cast<const void*>(9u), &autocentre) < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFBB0)), channel);
    }
    return 1u;
}

unsigned DeviceEnumeration::OnDevice(const DeviceInstance* instance) {
    return OpenEnumeratedDevice(instance);
}

int DeviceEnumeration::Configure(void* window) {
    void* volatile* const devices = ::nfs::Opaque(EnumeratedDevices());
    for (unsigned channel = 0; channel < 2u; ++channel) {
        void* const device = devices[channel];
        if (device == nullptr) {
            continue;
        }
        int result = ::nfs::platform::input::SetDeviceDataFormat(
            device, JoystickFormat());
        if (result < 0) {
            ::nfs::input::InputDiagnostics::WriteDebugLine(
                reinterpret_cast<const char*>(NFS_AT(rdata_008AFC98)), channel);
            return result;
        }
        void* const cooperativeDevice = devices[channel];
        result = ::nfs::platform::input::SetDeviceCooperativeLevel(
            cooperativeDevice, window, 5u);
        if (result < 0) {
            ::nfs::input::InputDiagnostics::WriteDebugLine(
                reinterpret_cast<const char*>(NFS_AT(rdata_008AFC58)), channel);
            return result;
        }
    }
    return 0;
}

unsigned DeviceEnumeration::SetAxisRange(const DeviceObjectView* object,
                                         void* device) {
    if (device == nullptr) {
        return 1u;
    }
    const unsigned type =
        static_cast<const volatile DeviceObjectView*>(object)->type;
    if ((type & 3u) == 0u) {
        return 1u;
    }

    DevicePropertyRange range;
    range.header.size = 0x18u;
    range.header.headerSize = 0x10u;
    range.header.object = type;
    range.header.how = 2u;
    range.minimum = -10000;
    range.maximum = 10000;
    if (::nfs::platform::input::SetDeviceProperty(
            device, reinterpret_cast<const void*>(4u), &range) < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFCD4)));
        return 0u;
    }
    return 1u;
}

unsigned DeviceEnumeration::OnAxis(const DeviceObjectView* object,
                                   void* device) {
    if (device == nullptr) {
        return 0u;
    }
    return SetAxisRange(object, device);
}

int DeviceEnumeration::CountForceAxis(const DeviceObjectView* object,
                                       unsigned* count) {
    auto* const current = static_cast<volatile unsigned*>(count);
    const unsigned char flags =
        static_cast<const volatile DeviceObjectView*>(object)->flags;
    if ((flags & 1u) != 0u) {
        *current = *current + 1u;
    }
    if (*current > 2u) {
        *current = 2u;
    }
    return 1;
}

}  // namespace nfs::input
