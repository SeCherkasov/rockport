#include "game/input/devices/device_manager.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/devices/device_manager_publication.h"
#include "game/input/library/input_library_memory.h"
#include "game/input/devices/native_device.h"

#include "core/original.h"
#include "game/input/events/device_event_queue.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {

namespace {
using AliasWord __attribute__((may_alias)) = unsigned;

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    const unsigned table = *static_cast<const volatile unsigned*>(object);
    return *reinterpret_cast<Fn* const volatile*>(table + offset);
}

const volatile unsigned char& LowFlags(const unsigned& flags) {
    return *reinterpret_cast<const volatile unsigned char*>(&flags);
}
}  // namespace

void DeviceManagerState::Initialize(const DeviceManagerDescription* source) {
    auto* const fields = static_cast<volatile DeviceManagerState*>(this);
    fields->vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceManagerState);
    fields->description.unk_00 = 0u;
    fields->description.unk_04 = 0u;
    fields->description.onDevice = nullptr;
    fields->description.context = nullptr;
    fields->description.effectEntryCount = 0u;
    fields->description.eventCapacity = 0x20u;
    fields->deviceCount = 0;
    fields->unk_a4 = 0u;
    fields->unk_a8 = 0u;
    fields->unk_ac = 0u;
    fields->events = nullptr;
    fields->references = 1u;
    // Forward DWORD transfers preserve overlap with the preceding stores.
    unsigned from = reinterpret_cast<unsigned>(source);
    unsigned into = reinterpret_cast<unsigned>(&description);
    for (unsigned index = 0; index != 6u; ++index) {
        const unsigned word = *reinterpret_cast<const volatile AliasWord*>(from);
        *reinterpret_cast<volatile AliasWord*>(into) = word;
        from += 4u;
        into += 4u;
    }
    InputLibraryMemory::Fill(devices, 0, 0x80u);
    fields->deviceCount = 0;

    auto* const queue = static_cast<DeviceEventQueue*>(InputLibraryMemory::Allocate(0x14));
    DeviceEventQueue* made = nullptr;
    if (queue != nullptr) {
        const unsigned capacity = fields->description.eventCapacity;
        queue->Initialize(capacity);
        made = queue;
    }
    fields->events = made;
}

void DeviceManagerState::Destroy() {
    auto* const fields = static_cast<volatile DeviceManagerState*>(this);
    void* object = fields->events;
    fields->vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceManagerState);
    using DeleteObject = void* NFS_THISCALL(void*, unsigned);
    for (;;) {
        if (object != nullptr) {
            Slot<DeleteObject>(object, 0u)(object, 1u);
        }
        if (fields->deviceCount <= 0) {
            break;
        }
        object = fields->devices[0];
    }
    fields->deviceCount = 0;
    base.Destroy();
}

void* DeviceManagerState::Delete(const unsigned& flags) {
    Destroy();
    if ((LowFlags(flags) & 1u) != 0u) {

        InputLibraryMemory::FreeSized(this, 0xb4u);
    }
    return this;
}

int DeviceManagerState::AddRef() {
    auto* const fields = static_cast<volatile DeviceManagerState*>(this);
    fields->references = fields->references + 1u;
    const unsigned result = fields->references;
    return __builtin_bit_cast(int, result);
}

int DeviceManagerState::Release() {
    auto* const fields = static_cast<volatile DeviceManagerState*>(this);
    const unsigned decremented = fields->references - 1u;
    fields->references = decremented;
    const unsigned result = fields->references;
    if (decremented != 0u) {
        return __builtin_bit_cast(int, result);
    }
    auto& current = detail::PublishedDeviceManager();
    if (this == reinterpret_cast<DeviceManagerState*>(current)) {
        current = nullptr;
    }
    using DeleteObject = void* NFS_THISCALL(void*, unsigned);
    Slot<DeleteObject>(this, 0x1cu)(this, 1u);
    InputLibraryMemory::Release();
    return 0;
}

void DeviceManagerState::Poll() {
    auto* const fields = static_cast<volatile DeviceManagerState*>(this);
    DeviceEventQueue* const queue = fields->events;
    if (queue != nullptr) {
        queue->DiscardPending();
    }
    unsigned slot = reinterpret_cast<unsigned>(this) + 0x20u;
    unsigned index = 0u;
    using PollDevice = int NFS_THISCALL(void*);
    while (__builtin_bit_cast(int, index) < fields->deviceCount) {
        void* const device = *reinterpret_cast<void* const volatile*>(slot);
        if (device != nullptr) {
            Slot<PollDevice>(device, 0x10u)(device);
        }
        ++index;
        slot += 4u;
    }
}

DeviceEvent* DeviceManagerState::NextEvent() {
    DeviceEventQueue* const queue = static_cast<volatile DeviceManagerState*>(this)->events;
    return queue == nullptr ? nullptr : queue->Next();
}

unsigned DeviceManagerState::ReadUnkA4() {
    return static_cast<volatile DeviceManagerState*>(this)->unk_a4;
}

NativeDeviceState* NFS_THISCALL DeviceManagerState::ReadKeyboard(DeviceManagerState* manager) {
    return static_cast<volatile DeviceManagerState*>(manager)->keyboard;
}

unsigned DeviceManagerState::ReadUnkAc() {
    return static_cast<volatile DeviceManagerState*>(this)->unk_ac;
}

bool DeviceManagerState::AddDevice(NativeDeviceState* device) {
    auto* const fields = static_cast<volatile DeviceManagerState*>(this);
    const int used = fields->deviceCount;
    if (used >= 32) {
        return false;
    }
    const unsigned slot = reinterpret_cast<unsigned>(this) + 0x20u +
                          static_cast<unsigned>(used) * 4u;
    *reinterpret_cast<void* volatile*>(slot) = device;
    const unsigned incremented = static_cast<unsigned>(fields->deviceCount) + 1u;
    fields->deviceCount = __builtin_bit_cast(int, incremented);
    switch (static_cast<const volatile NativeDeviceState*>(device)->kind) {
    case 1u:
        fields->keyboard = device;
        break;
    case 2u:
        fields->mouse = device;
        break;
    case 3u:
        fields->otherDevice = device;
        break;
    default:
        break;
    }
    return true;
}

bool DeviceManagerState::RemoveDevice(NativeDeviceState* device) {
    if (device == nullptr) {
        return false;
    }
    auto* const fields = static_cast<volatile DeviceManagerState*>(this);
    const int initialCount = fields->deviceCount;
    if (initialCount <= 0) {
        return false;
    }
    unsigned index = 0u;
    unsigned slot = reinterpret_cast<unsigned>(this) + 0x20u;
    while (*reinterpret_cast<void* const volatile*>(slot) != device) {
        ++index;
        slot += 4u;
        if (__builtin_bit_cast(int, index) >= fields->deviceCount) {
            return false;
        }
    }
    const unsigned lastIndex = static_cast<unsigned>(initialCount) - 1u;
    fields->deviceCount = __builtin_bit_cast(int, lastIndex);
    const unsigned lastSlot = reinterpret_cast<unsigned>(this) + 0x20u + lastIndex * 4u;
    void* const last = *reinterpret_cast<void* const volatile*>(lastSlot);
    *reinterpret_cast<void* volatile*>(slot) = last;
    if (fields->otherDevice == device) {
        fields->otherDevice = nullptr;
    }
    if (fields->keyboard == device) {
        fields->keyboard = nullptr;
    }
    if (fields->mouse == device) {
        fields->mouse = nullptr;
    }
    return true;
}

}  // namespace nfs::input
