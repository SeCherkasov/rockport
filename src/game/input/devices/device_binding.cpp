#include "game/input/devices/device_state.h"
#include "game/input/devices/device_classification.h"
#include "game/input/devices/device_enumeration_callbacks.h"
#include "game/input/diagnostics/input_diagnostics.h"

#include "core/original.h"
#include "platform/input.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {

int DevicePollingState::BindForceFeedback() {
    DeviceInstance description;
    auto* const fields = static_cast<volatile DevicePollingState*>(this);
    auto* const descriptionFields =
        static_cast<volatile DeviceInstance*>(&description);

    const auto* const deviceCallback = reinterpret_cast<const void*>(&OnEnumeratedDevice);
    const auto* const axisCallback = reinterpret_cast<const void*>(&OnForceAxis);
    void* const driver = DeviceEnumeration::VolatileDriverSlot();
    int result = ::nfs::platform::input::EnumerateDevices(
        driver, 4u, deviceCallback, nullptr, 1u);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFF80)));
        return result;
    }

    fields->capabilities.joystick[0] = DeviceEnumeration::JoystickClass(0);
    fields->capabilities.driving[0] = device_classification::Driving(0);
    fields->capabilities.gamepad[0] = device_classification::Gamepad(0);
    fields->capabilities.joystick[1] = DeviceEnumeration::JoystickClass(1);
    fields->capabilities.driving[1] = device_classification::Driving(1);
    fields->capabilities.gamepad[1] = device_classification::Gamepad(1);

    void* const firstDevice = DeviceEnumeration::EnumeratedDevices()[0];
    if (firstDevice == nullptr) {
        return 0;
    }
    fields->devices[0] = firstDevice;

    void* device = DeviceEnumeration::EnumeratedDevices()[0];
    auto& firstAxisCount = DeviceEnumeration::ForceAxisCount(0);
    result = ::nfs::platform::input::EnumerateObjects(
        device, axisCallback,
        const_cast<unsigned*>(&firstAxisCount), 3u);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFF40)));
        return result;
    }

    fields->axisCounts[0] = firstAxisCount;
    void* kept = fields->devices[0];
    descriptionFields->size = 0x244u;
    ::nfs::platform::input::DeviceInfo(kept, &description);
    const unsigned product = descriptionFields->productId.firstWord;
    if (product == 0xc291046du) {
        fields->capabilities.productC291[0] = 1u;
    } else if (product == 0xc218046du) {
        fields->capabilities.productC218[0] = 1u;
    }

    void* const secondDevice = DeviceEnumeration::EnumeratedDevices()[1];
    if (secondDevice == nullptr) {
        return 0;
    }
    fields->devices[1] = secondDevice;

    device = DeviceEnumeration::EnumeratedDevices()[1];
    auto& secondAxisCount = DeviceEnumeration::ForceAxisCount(1);
    result = ::nfs::platform::input::EnumerateObjects(
        device, axisCallback,
        const_cast<unsigned*>(&secondAxisCount), 3u);
    if (result < 0) {
        ::nfs::input::InputDiagnostics::WriteDebugLine(
            reinterpret_cast<const char*>(NFS_AT(rdata_008AFF00)));
        return result;
    }

    // Native 6dc6ec..6dc6f8 captures the first device before publishing count.
    const unsigned axisCount = secondAxisCount;
    kept = fields->devices[0];
    fields->axisCounts[1] = axisCount;
    descriptionFields->size = 0x244u;
    // The second query intentionally targets the first device again.
    ::nfs::platform::input::DeviceInfo(kept, &description);
    if (descriptionFields->productId.firstWord == 0xc291046du) {
        fields->capabilities.productC291[1] = 1u;
    }
    return 0;
}

}  // namespace nfs::input
