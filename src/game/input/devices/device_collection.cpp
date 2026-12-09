#include "game/message/io_module.h"
#include "game/runtime/original_data/objects.h"
#include "game/input/devices/device_factory.h"
#include "game/input/devices/steering_device.h"
#include "core/hash.h"
#include "core/hook.h"
#include "core/original.h"
#include "game/input/original_data/objects.h"

namespace nfs::message {
namespace {
DeviceFactory* volatile& RegisteredDeviceFactories() {
    return *reinterpret_cast<DeviceFactory* volatile*>(NFS_AT(bss_00920464));
}

unsigned RegisterGameDeviceFactory() {
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    auto* const node = reinterpret_cast<DeviceFactory*>(NFS_AT(bss_0092043C));
#else
    auto* const node = &gameDeviceFactory;
#endif
    auto& entry = static_cast<volatile DeviceFactory&>(*node);
    auto& head = RegisteredDeviceFactories();

    entry.nameHash = Named<decltype(HashString)>(&HashString)(
        reinterpret_cast<const char*>(NFS_AT(rdata_008A7D3C)));
    auto* const previous = head;
    entry.create = CodeAddress<DeviceFactory::Create*>(0x0063cd10u);
    entry.next = previous;
    head = node;
    return reinterpret_cast<unsigned>(previous);
}

DeviceFactory* FindFactory(unsigned key) {
    auto* node = RegisteredDeviceFactories();
    while (node != nullptr && node->nameHash != key) node = node->next;
    return node;
}
const char* FactoryName(unsigned address) { return reinterpret_cast<const char*>(address); }
}

void InputModule::AttachDevice(const char* factoryName) {
    DeviceFactory* const factory = FindFactory(HashString(factoryName));
    if (factory == nullptr) return;
    void* const device = factory->create(count);
    if (device == nullptr) return;
    DeviceSlot(count) = device;
    refused |= 1u << (static_cast<unsigned>(count) & 31u);
    count = static_cast<int>(static_cast<unsigned>(count) + 1u);
}

void InputModule::CollectDevices() {
    refused = 0;
    DeviceFactory* const factory = FindFactory(HashString(FactoryName(NFS_AT(rdata_008A7D3C))));
    void* const device = factory != nullptr ? factory->create(0) : nullptr;
    if (device != nullptr) {
        using Warm = void NFS_THISCALL(void*);
        (*reinterpret_cast<Warm***>(device))[3](device);
        DeviceSlot(count) = device;
        // GameDevice occupies its slot even when creation fails; on success
        // the original sets bit one independently of the current count.
        refused |= 1u;
    } else {
        DeviceSlot(count) = nullptr;
    }
    count = static_cast<int>(static_cast<unsigned>(count) + 1u);
    input::SteeringDevice::EnsureCreated();
    AttachDevice(FactoryName(NFS_AT(rdata_008A7D30)));
    AttachDevice(FactoryName(NFS_AT(rdata_008A7D20)));
}
}  // namespace nfs::message

namespace nfs::input {
void NFS_THISCALL CollectDevices(void* self) {
    static_cast<message::InputModule*>(self)->CollectDevices();
}
}
NFS_BIND_CODE(0x0063cbf0, nfs::input::CollectDevices);
NFS_DIAGNOSTIC_CODE(0x0063cbf0, nfs::input::CollectDevices);
NFS_BIND_CODE(0x0063cd00, nfs::input::CollectDevices);
NFS_DIAGNOSTIC_CODE(0x0063cd00, nfs::input::CollectDevices);

NFS_BIND_CODE(0x00886b80, nfs::message::RegisterGameDeviceFactory);
NFS_DIAGNOSTIC_CODE(0x00886b80, nfs::message::RegisterGameDeviceFactory);
