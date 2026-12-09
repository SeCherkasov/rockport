#include "game/memory/pools/platform_block_transfers.h"
#include "game/input/library/input_device_vtables.h"
#include "game/memory/runtime_memory.h"
#include "game/input/devices/native_device.h"
#include "game/input/library/input_library_memory.h"

#include "core/original.h"
#include "game/input/devices/device_manager.h"
#include "platform/input.h"
#include "core/original_data/shared/objects.h"

namespace nfs::file {
unsigned THREAD_yield(unsigned milliseconds);
}  // namespace nfs::file

namespace nfs::input {

void NativeDeviceConnection::Initialize(unsigned kind, const unsigned& managerWord) {
    buffer.Initialize(0u, kind);
    auto* const fields = static_cast<volatile NativeDeviceConnection*>(this);
    fields->manager = reinterpret_cast<DeviceManager*>(
        static_cast<const volatile unsigned&>(managerWord));
    fields->buffer.state.vtable = InputDeviceVtableAddress(InputDeviceTable::NativeDeviceConnection);
}

void* NativeDeviceConnection::Open(const void* descriptor, void* const& format) {
    auto* const fields = static_cast<volatile NativeDeviceConnection*>(this);
    DeviceManager* const owner = fields->manager;
    void* const factory = static_cast<volatile DeviceManager*>(owner)->driver;
    const unsigned guid = reinterpret_cast<unsigned>(descriptor) + 4u;
    if (platform::input::CreateDevice(
            factory, reinterpret_cast<const void*>(guid), &driver, nullptr) != 0) {
        return nullptr;
    }
    fields->buffer.state.platformDevice = fields->driver;

    alignas(4) unsigned char description[0x244];
    InputLibraryMemory::Fill(description, 0, sizeof description);
    void* device = fields->driver;
    *reinterpret_cast<volatile unsigned*>(description) = 0x244u;
    if (platform::input::DeviceInfo(device, description) == 0) {
        ::nfs::memory::PlatformBlockTransfers::Copy(buffer.state.instanceName, description + 0x28, 0x103u);
        ::nfs::memory::PlatformBlockTransfers::Copy(buffer.state.productName, description + 0x12c, 0x103u);
    }
    device = fields->driver;
    void* const selectedFormat = static_cast<void* const volatile&>(format);
    if (platform::input::SetDeviceDataFormat(device, selectedFormat) != 0) {
        return nullptr;
    }
    DeviceManager* const currentOwner = fields->manager;
    const unsigned extraWord =
        static_cast<volatile DeviceManager*>(currentOwner)->state.description.unk_04;
    if (extraWord == 0u) {
        return fields->driver;
    }
    device = fields->driver;
    if (platform::input::SetDeviceCooperativeLevel(
            device, reinterpret_cast<void*>(extraWord), 5) == 0) {
        return fields->driver;
    }
    return nullptr;
}

int NativeDeviceConnection::Acquire() {
    auto* const fields = static_cast<volatile NativeDeviceConnection*>(this);
    void* device = fields->driver;
    int result = platform::input::AcquireDevice(device);
    if (result == 0) {
        return 0;
    }
    if (result == static_cast<int>(0x8007001eu)) {
        do {
            device = fields->driver;
            result = platform::input::AcquireDevice(device);
            file::THREAD_yield(0u);
        } while (result == static_cast<int>(0x8007001eu));
    }
    return 4;
}

int NativeDeviceConnection::Release() {
    auto* const fields = static_cast<volatile NativeDeviceConnection*>(this);
    void* device = fields->driver;
    if (device != nullptr) {
        platform::input::UnacquireDevice(device);
        device = fields->driver;
        if (device != nullptr) {
            platform::input::ReleaseDevice(device);
            fields->driver = nullptr;
        }
    }
    return 0;
}

void NativeDeviceConnection::Destroy() {
    auto* const fields = static_cast<volatile NativeDeviceConnection*>(this);
    fields->buffer.state.vtable = InputDeviceVtableAddress(InputDeviceTable::NativeDeviceConnection);
    Release();
    void* const block = fields->driver;
    if (block != nullptr) {
        ::nfs::memory::runtime::Release(block);
        fields->driver = nullptr;
    }
    buffer.Destroy();
}

void* NativeDeviceConnection::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 0x46cu);
    }
    return this;
}

}  // namespace nfs::input
