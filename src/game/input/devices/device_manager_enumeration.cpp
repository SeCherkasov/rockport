#include "game/input/devices/device_manager.h"
#include "game/input/devices/device_manager_publication.h"
#include "game/input/devices/native_device.h"
#include "game/input/devices/native_joystick.h"

#include "core/opaque.h"
#include "core/original.h"
#include "platform/input.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
void* Alloc_7f19ab(unsigned size);
int NFS_STDCALL Create_7f1a6b(void* descriptor, void* owner);

int DeviceManager::Enumerate() {
    void* const heldDriver = static_cast<volatile DeviceManager*>(this)->driver;
    platform::input::EnumerateDevices(
        heldDriver, 0u, reinterpret_cast<void*>(&Create_7f1a6b), this, 1u);
    return 0;
}

int DeviceManager::OnEnumeratedDevice(void* descriptor) {
    const unsigned char kind =
        *reinterpret_cast<const volatile unsigned char*>(
            reinterpret_cast<unsigned>(descriptor) + 0x24u);
    void* made = nullptr;
    if (kind == 0x12u || kind == 0x13u) {
        void* const block = Alloc_7f19ab(0x46cu);
        if (block != nullptr) {
            if (kind == 0x12u) {
                const void* const spec = descriptor;
                static_cast<NativeMouse*>(block)->Initialize(this, spec);
                made = block;
            } else {
                const void* const spec = descriptor;
                static_cast<NativeKeyboard*>(block)->Initialize(this, spec);
                made = block;
            }
        }
    } else if (kind > 0x13u && kind <= 0x18u) {
        void* const block = Alloc_7f19ab(0x4a4u);
        if (block != nullptr) {
            const void* const specification = descriptor;
            static_cast<NativeJoystick*>(block)->Initialize(this, specification);
            made = block;
        }
        auto& serial = detail::JoystickSerial();
        const unsigned previous = serial;
        serial = serial + 1u;
        const unsigned address = reinterpret_cast<unsigned>(made) + 0xcu;
        *reinterpret_cast<volatile unsigned*>(address) = previous;
    } else {
        return 1;
    }
    if (made == nullptr) {
        return 1;
    }
    const unsigned descriptionAddress = Opaque(reinterpret_cast<unsigned>(this) + 4u);
    if (descriptionAddress == 0u) {
        return 1;
    }
    auto* const description =
        reinterpret_cast<const volatile DeviceManagerDescription*>(descriptionAddress);
    auto* const callback = description->onDevice;
    if (callback == nullptr) {
        return 1;
    }
    void* const context = description->context;
    if (callback(made, context, this) == 0) {
        const unsigned table = *static_cast<const volatile unsigned*>(made);
        using DeleteDevice = void NFS_THISCALL(void*, int);
        auto* const destroy = *reinterpret_cast<DeleteDevice* const volatile*>(table);
        destroy(made, 1);
    }
    return 1;
}

}  // namespace nfs::input
