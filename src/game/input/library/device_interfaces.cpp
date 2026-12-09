#include "game/input/library/device_interfaces.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/library/input_library_memory.h"

#include "core/hook.h"
#include "core/original.h"
#include "game/memory/runtime_memory.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {

void DeviceManagerInterface::Destroy() {
    static_cast<volatile DeviceManagerInterface*>(this)->vtable =
        InputDeviceVtableAddress(InputDeviceTable::DeviceManagerInterface);
}

void* DeviceManagerInterface::Delete(const unsigned& flags) {
    const unsigned char captured =
        *reinterpret_cast<const volatile unsigned char*>(&flags);
    Destroy();
    if ((captured & 1u) != 0u) {
        memory::runtime::Release(this);
    }
    return this;
}

DeviceEffectInterface* NFS_THISCALL DeviceEffectInterface::ConstructEntry(
        DeviceEffectInterface* self) {
    self->Initialize();
    return self;
}

void DeviceEffectInterface::Initialize() {
    static_cast<volatile DeviceEffectInterface*>(this)->vtable =
        InputDeviceVtableAddress(InputDeviceTable::DeviceEffectInterface);
}

void DeviceEffectInterface::Destroy() {
    static_cast<volatile DeviceEffectInterface*>(this)->vtable =
        InputDeviceVtableAddress(InputDeviceTable::DeviceEffectInterface);
}

void* DeviceEffectInterface::Delete(const unsigned& flags) {
    const unsigned char captured =
        *reinterpret_cast<const volatile unsigned char*>(&flags);
    Destroy();
    if ((captured & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 4u);
    }
    return this;
}

}  // namespace nfs::input

NFS_BIND_CODE(0x007f35c5, nfs::input::DeviceEffectInterface::ConstructEntry);
NFS_DIAGNOSTIC_CODE(0x007f35c5, nfs::input::DeviceEffectInterface::ConstructEntry);
