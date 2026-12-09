#include "game/memory/runtime_memory.h"
#include "game/input/library/input_device_vtables.h"
#include "game/array/element_lifetime.h"
#include "game/input/devices/device_manager.h"
#include "game/input/devices/device_manager_publication.h"
#include "game/input/library/input_library_memory.h"

#include "core/original.h"
#include "platform/input.h"
#include "platform/threads.h"
#include "game/ai/original_data/objects.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
long NFS_STDCALL DirectInput8Create_7e87f0(
    void* instance, unsigned version, const void* iid, void** out, void* outer);

namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    const unsigned table = *static_cast<const volatile unsigned*>(object);
    return *reinterpret_cast<Fn* const volatile*>(table + offset);
}
}  // namespace

DeviceManager* DeviceManager::Current() {
    return detail::PublishedDeviceManager();
}

DeviceManager* DeviceManager::Instance(const DeviceManagerDescription* description) {
    DeviceManager* const current = Current();
    if (current != nullptr) {
        return current;
    }

    const unsigned object = static_cast<const volatile DeviceManagerDescription*>(description)->unk_00;
    InputLibraryMemory::Install(reinterpret_cast<void*>(object));
    auto* const block = static_cast<DeviceManager*>(InputLibraryMemory::Allocate(0xbcu));
    DeviceManager* made = nullptr;
    if (block != nullptr) {
        block->Initialize(description);
        made = block;
    }
    detail::PublishedDeviceManager() = made;
    return made;
}

void DeviceManager::Initialize(const DeviceManagerDescription* description) {
    state.Initialize(description);
    auto* const fields = static_cast<volatile DeviceManager*>(this);
    const unsigned count = fields->state.description.effectEntryCount;
    fields->state.vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceManager);
    fields->driver = nullptr;
    fields->effectEntries = nullptr;
    if (count != 0u) {

        unsigned char* const block = static_cast<unsigned char*>(InputLibraryMemory::AllocateArray(count * 0x7cu + 4u));
        DeviceEffectEntry* array = nullptr;
        if (block != nullptr) {
            *reinterpret_cast<volatile unsigned*>(block) = count;
            array = reinterpret_cast<DeviceEffectEntry*>(block + 4);
            ::nfs::array::ForEachStridedElement(
                array, 0x7c, __builtin_bit_cast(int, count), reinterpret_cast<::nfs::array::ElementLifetimeCallback*>(&Construct_7f2bd1));
        }
        fields->effectEntries = array;
    }
    void* const module = platform::ModuleHandle(nullptr);
    if (DirectInput8Create_7e87f0(
            module, 0x800u, reinterpret_cast<const void*>(NFS_AT(rdata_008C0646, 0x16)),
            &driver, nullptr) == 0) {
        Enumerate();
    }
    detail::JoystickSerial() = 0u;
}

void DeviceManager::Destroy() {
    auto* const fields = static_cast<volatile DeviceManager*>(this);
    DeviceEffectEntry* const array = fields->effectEntries;
    fields->state.vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceManager);
    if (array != nullptr) {
        const unsigned block = reinterpret_cast<unsigned>(array) - 4u;
        if (*reinterpret_cast<const volatile unsigned*>(block) != 0u) {
            using DeleteArray = void* NFS_THISCALL(void*, unsigned);
            Slot<DeleteArray>(array, 0u)(array, 3u);
        } else {
            ::nfs::memory::runtime::Release(reinterpret_cast<void*>(block));
        }
    }
    void* const heldDriver = fields->driver;
    if (heldDriver != nullptr) {
        platform::input::ReleaseDriver(heldDriver);
        fields->driver = nullptr;
    }
    state.Destroy();
}

void* DeviceManager::Delete(const unsigned& flags) {
    Destroy();
    const unsigned char lowFlags =
        *reinterpret_cast<const volatile unsigned char*>(&flags);
    if ((lowFlags & 1u) != 0u) {

        InputLibraryMemory::FreeSized(this, 0xbcu);
    }
    return this;
}

DeviceEffectEntry* DeviceManager::FindFreeEffectEntry() {
    auto* const fields = static_cast<volatile DeviceManager*>(this);
    DeviceEffectEntry* const array = fields->effectEntries;
    if (array == nullptr) {
        return nullptr;
    }
    const unsigned count = fields->state.description.effectEntryCount;
    unsigned entry = reinterpret_cast<unsigned>(array);
    for (unsigned index = 0; index < count; ++index) {
        if (reinterpret_cast<const volatile DeviceEffectEntry*>(entry)->inUse == 0u) {
            return reinterpret_cast<DeviceEffectEntry*>(entry);
        }
        entry += 0x7cu;
    }
    return nullptr;
}

}  // namespace nfs::input
