#include "game/input/events/device_event.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/library/input_library_memory.h"
#include "game/input/library/input_array.h"

#include "core/original.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
void NFS_THISCALL Destroy_7f3450(void* self);

void DeviceEvent::Initialize() {
    auto* const fields = static_cast<volatile DeviceEvent*>(this);
    fields->vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceEvent);
    fields->device = 0;
    fields->kind = 3;
    fields->controlKind = 0;
    fields->controlIndex = 0;
    fields->tick = 0;
}

void DeviceEvent::Destroy() {
    static_cast<volatile DeviceEvent*>(this)->vtable =
        InputDeviceVtableAddress(InputDeviceTable::DeviceEvent);
}

void* DeviceEvent::Delete(const unsigned& flags) {
    const unsigned release =
        *reinterpret_cast<const volatile unsigned char*>(&flags) & 1u;
    // Native 7f345a tests the flag before publishing the destructor table.
    asm volatile("" : : "r"(release) : "memory");
    Destroy();
    if (release != 0) {
        InputLibraryMemory::FreeSized(this, 0x24u);
    }
    return this;
}

DeviceEvent* DeviceEvent::CopyPayload(const DeviceEvent* source) {
    const unsigned destination = reinterpret_cast<unsigned>(this);
    const unsigned bytes = reinterpret_cast<unsigned>(source);
    for (unsigned offset = 4; offset != 0x24; offset += 4) {
        __builtin_memcpy(reinterpret_cast<void*>(destination + offset),
                         reinterpret_cast<const void*>(bytes + offset), 4);
        asm volatile("" : : : "memory");
    }
    return this;
}

void DeviceEventRecord::Initialize() {
    event.Initialize();
}

void* DeviceEventRecord::DeleteStorage(const int& flags) {
    const auto& flagByte =
        *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((flagByte & 2u) != 0) {
        void* const header = reinterpret_cast<void*>(
            reinterpret_cast<unsigned>(this) - 4u);
        const int count = *static_cast<const volatile int*>(header);
        InputArrayView{reinterpret_cast<unsigned char*>(this), 0x28u, count}
            .DestroyElements(&Destroy_7f3450);
        if ((flagByte & 1u) != 0) {
            InputLibraryMemory::Free(header);
        }
        return header;
    }
    event.Destroy();
    if ((flagByte & 1u) != 0) {
        InputLibraryMemory::FreeSized(this, 0x28u);
    }
    return this;
}

}  // namespace nfs::input
