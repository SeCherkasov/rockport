#include "game/input/devices/native_device.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/library/input_library_memory.h"

#include "core/original.h"
#include "game/file/filesystem/platform_services.h"
#include "game/input/controller.h"
#include "game/input/devices/device_manager.h"
#include "game/input/events/device_event_queue.h"
#include "game/input/devices/native_device_formats.h"
#include "platform/input.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {

void NativeMouse::Initialize(DeviceManager* owner, const void* const& descriptor) {
    const unsigned ownerWord = reinterpret_cast<unsigned>(owner);
    connection.Initialize(2u, ownerWord);
    void* const format = MouseFormat();
    const void* const capturedDescriptor =
        static_cast<const void* const volatile&>(descriptor);
    auto* const fields = static_cast<volatile NativeMouse*>(this);
    fields->state.vtable = InputDeviceVtableAddress(InputDeviceTable::NativeMouse);
    connection.Open(capturedDescriptor, format);
    connection.Acquire();
    InputLibraryMemory::Fill(&sample, 0, 0x14u);
    DeviceManager* const currentOwner = fields->manager;
    currentOwner->state.AddDevice(&state);
}

void NativeMouse::Destroy() {
    auto* const fields = static_cast<volatile NativeMouse*>(this);
    fields->state.vtable = InputDeviceVtableAddress(InputDeviceTable::NativeMouse);
    connection.Release();
    DeviceManager* const owner = fields->manager;
    owner->state.RemoveDevice(&state);
    connection.Destroy();
}

void* NativeMouse::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 0x46cu);
    }
    return this;
}

int NativeMouse::Poll() {
    auto* const fields = static_cast<volatile NativeMouse*>(this);
    if (fields->driver == nullptr) {
        return 5;
    }
    NativeMouseSample current;
    InputLibraryMemory::Fill(&current, 0, sizeof current);
    void* const device = fields->driver;
    const int result = platform::input::ReadDeviceState(device, sizeof current, &current);
    controller::ProcessDeviceState(sizeof current, &current, result == 0);
    if (result != 0) {
        const unsigned table = fields->state.vtable;
        using LostDevice = void NFS_THISCALL(void*);
        auto* const callback = *reinterpret_cast<LostDevice* const volatile*>(table + 8u);
        callback(this);
        return 0;
    }
    DeviceManager* const owner = fields->manager;
    DeviceEventQueue* const queue = static_cast<volatile DeviceManager*>(owner)->state.events;
    if (queue == nullptr) {
        return 0;
    }

    unsigned eventWords[9];
    auto* const event = reinterpret_cast<DeviceEvent*>(eventWords);
    auto* const payload = static_cast<volatile unsigned*>(eventWords);
    event->Initialize();
    InputLibraryMemory::Fill(eventWords, 0, 0x24u);
    payload[1] = reinterpret_cast<unsigned>(this);
    const unsigned tick = ::nfs::file::CurrentTick();
    auto* const sampleFields = static_cast<const volatile NativeMouseSample*>(&current);
    const unsigned z = sampleFields->z;
    const unsigned y = sampleFields->y;
    payload[5] = tick;
    const unsigned x = sampleFields->x;
    if (x != 0u || y != 0u || z != 0u) {
        fields->sample.x = x;
        fields->sample.z = z;
        fields->sample.y = y;
        payload[3] = 2u;
        payload[2] = 4u;
        queue->Post(event);
    }
    for (unsigned button = 0u; button != 8u; ++button) {
        const unsigned char value = sampleFields->buttons[button];
        if (value == fields->sample.buttons[button]) {
            continue;
        }
        fields->sample.buttons[button] = value;
        payload[3] = 1u;
        payload[4] = button;
        payload[2] = value != 0u ? 2u : 3u;
        queue->Post(event);
    }
    event->Destroy();
    return 0;
}

}  // namespace nfs::input
