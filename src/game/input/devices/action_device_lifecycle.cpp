#include "core/original_data/shared/gameplay_numeric_constants.h"
#include "core/hook.h"
#include "game/input/devices/action_device_table.h"
#include "game/memory/legacy/memory.h"
#include "game/memory/runtime_memory.h"
#include "game/stl/vectors/releasevectorstorage.h"
#include "game/sim/interface_registry.h"
#include "game/input/bindings/action_binding_runtime.h"
#include "game/input/devices/action_device.h"
#include "game/input/devices/device_runtime_slots.h"
#include "game/memory/pools/fast_memory.h"

#include "game/input/feedback/vehicle_force_feedback.h"
#include "core/opaque.h"
#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "game/input/original_data/objects.h"
#include "core/original_data/shared/objects.h"
#include "core/original_data/unreferenced/objects.h"

#include <bit>

namespace nfs::input {
__attribute__((naked, noipa)) unsigned char NFS_THISCALL ActionDeviceDefaultSlot1(const ActionDevice*) {
    asm volatile("movb $1, %%al\n\tret" ::: "eax");
}

void* Fill_7f0fe0(void* block, int value, unsigned size);
}

namespace nfs::input {
namespace {

using BaseDestroy = void* NFS_THISCALL(void*);
using InterfaceDestroy = void NFS_THISCALL(void*);
using ReleaseFailedPoolAllocation = void(void*, unsigned);
using QueueClear = void NFS_THISCALL(void*);
using DeleteFeedback = void NFS_THISCALL(void*, unsigned);

volatile unsigned& InstanceCount() {
    return *reinterpret_cast<volatile unsigned*>(NFS_AT(bss_009203C0));
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    void* const table = *static_cast<void* const volatile*>(object);
    return *reinterpret_cast<Fn* const volatile*>(
        reinterpret_cast<unsigned>(table) + offset);
}

sim::InterfaceRegistry* RegistrationList(ActionDevice* device) {
    return reinterpret_cast<sim::InterfaceRegistry*>(
        reinterpret_cast<unsigned>(device) + offsetof(ActionDevice, registrationStorage));
}

struct DeviceCleanup {
    ActionDevice* device;
    unsigned channel;
    void* volatile helper = nullptr;
    volatile int stage = -1;
    bool nullableInterface;
};

void ReleaseNextCredit(void* payload) {
    auto& cleanup = *static_cast<DeviceCleanup*>(payload);
    const int stage = cleanup.stage;
    cleanup.stage = stage - 1;
    if (stage == 2) {
        ::nfs::memory::runtime::Release(cleanup.helper);
    } else if (stage == 1) {
        const unsigned self = Opaque(reinterpret_cast<unsigned>(cleanup.device));
        void* const member = cleanup.nullableInterface && self == 0u
            ? nullptr : reinterpret_cast<void*>(self + 0x2cu);
        CodeAt<InterfaceDestroy>(0x00621e20u)(member);
    } else {
        reinterpret_cast<ActionDeviceBase*>(cleanup.device)->Destroy();
    }
}

void ReleaseRemainingCredits(void* payload) {
    if (static_cast<DeviceCleanup*>(payload)->stage >= 0) {
        platform::RunWithRuntimeCleanup(
            ReleaseNextCredit, ReleaseRemainingCredits, payload);
    }
}

void InitializeDevice(void* payload) {
    auto& cleanup = *static_cast<DeviceCleanup*>(payload);
    ActionDevice* const device = cleanup.device;
    auto* const fields = static_cast<volatile ActionDevice*>(device);
    void* const list = RegistrationList(device);
    sim::InterfaceRegistry::Initialize(list, 4u);
    fields->vtable = NFS_AT(rdata_008A7B50);
    fields->channel = cleanup.channel;
    fields->valueScale = 1.0f;
    cleanup.stage = 0;
    fields->bindingInterface.vtable = NFS_AT(sharedUnitAndBaseInterface, 4);
    fields->bindingInterface.registrationList = list;
    static_cast<sim::InterfaceRegistry*>(list)->Insert(
        CodeAddress(0x00621e10u), &device->bindingInterface);
    fields->bindingInterface.vtable = NFS_AT(actionBindingInterfaceTable);
    fields->bindingInterface.vtable = NFS_AT(actionDeviceBindingDispatch);
    cleanup.stage = 1;
    fields->vtable = NFS_AT(actionDeviceDispatch);

    for (unsigned index = 0; index < 0x100u; ++index) {
        volatile ActionRow& row = fields->rowStorage[index];
        row.hash = 0;
        row.kind = 0;
        row.hash = *reinterpret_cast<const volatile unsigned*>(NFS_AT(sharedNullGameKey));
        row.previous = nullptr;
        row.current = nullptr;
    }
    fields->count = 0;
    if (InstanceCount() == 0u) {
        DeviceRegistry::Initialize();
        fields->rows = device->rowStorage;
        fields->previousValues = device->previousStorage;
        fields->currentValues = device->currentStorage;
        Fill_7f0fe0(device->previousStorage, 0, 0x400u);
        Fill_7f0fe0(fields->currentValues, 0, 0x400u);
        fields->capturingBinding = 0;
        fields->captureMode = 1;
        fields->selectedAction = 0;
        fields->selectedSlot = 0;
    }
    void* const block = ::nfs::memory::runtime::Allocate(0x20u);
    cleanup.helper = block;
    cleanup.stage = 2;
    if (block != nullptr) {
        static_cast<VehicleForceFeedback*>(block)->Initialize(
            std::bit_cast<int>(cleanup.channel));
    }
    cleanup.stage = 1;
    fields->feedback = static_cast<VehicleForceFeedback*>(block);
    DeviceRegistry::ProbePadNameSuffix();
    InstanceCount() = InstanceCount() + 1u;
    cleanup.stage = -1;
}

void DestroyDevice(void* payload) {
    auto& cleanup = *static_cast<DeviceCleanup*>(payload);
    ActionDevice* const device = cleanup.device;
    auto* const fields = static_cast<volatile ActionDevice*>(device);
    fields->vtable = NFS_AT(actionDeviceDispatch);
    fields->bindingInterface.vtable = NFS_AT(actionDeviceBindingDispatch);
    const unsigned count = InstanceCount() - 1u;
    cleanup.stage = 1;
    InstanceCount() = count;
    if (count == 0u) {
        void* const queue = ActionDispatcher();
        Slot<QueueClear>(queue, 4u)(queue);
    }
    void* const feedback = fields->feedback;
    if (feedback != nullptr) {
        Slot<DeleteFeedback>(feedback, 0u)(feedback, 1u);
    }
    fields->bindingInterface.vtable = NFS_AT(sharedUnitAndBaseInterface, 4);
    void* const list = fields->bindingInterface.registrationList;
    cleanup.stage = 0;
    static_cast<sim::InterfaceRegistry*>(list)->Remove(&device->bindingInterface);
    cleanup.stage = -1;
    fields->vtable = NFS_AT(rdata_008A7B50);
    ::nfs::stl::ReleaseFastEightByteVectorStorage(RegistrationList(device));
}

struct DeviceAllocation {
    ActionDevice* volatile block = nullptr;
    unsigned channel;
    volatile bool armed = false;
};

void ReleaseFailedDevice(void* payload) {
    auto& allocation = *static_cast<DeviceAllocation*>(payload);
    if (allocation.armed) {
        ActionDevice* const block = allocation.block;
        allocation.armed = false;
        CodeAt<ReleaseFailedPoolAllocation>(0x00627b50u)(block, 0x1858u);
    }
}

void CreateDevice(void* payload) {
    auto& allocation = *static_cast<DeviceAllocation*>(payload);
    auto* const block = static_cast<ActionDevice*>(
        ::nfs::memory::FastMemAlloc(
            ::nfs::memory::kFastMem, 0x1858u, nullptr));
    allocation.block = block;
    allocation.armed = true;
    if (block != nullptr) {
        block->Initialize(allocation.channel);
    }
    allocation.armed = false;
}

}  // namespace

ActionDevice* ActionDevice::Create(unsigned channel) {
    DeviceAllocation allocation{nullptr, channel, false};
    platform::RunWithRuntimeCleanup(CreateDevice, ReleaseFailedDevice, &allocation);
    return allocation.block;
}

void ActionDevice::Initialize(unsigned channelIndex) {
    DeviceCleanup cleanup{this, channelIndex, nullptr, -1, false};
    platform::RunWithRuntimeCleanup(
        InitializeDevice, ReleaseRemainingCredits, &cleanup);
}

void ActionDevice::Destroy() {
    DeviceCleanup cleanup{this, 0u, nullptr, -1, true};
    platform::RunWithRuntimeCleanup(DestroyDevice, ReleaseRemainingCredits, &cleanup);
}

void* ActionDevice::Delete(const unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0u &&
        Opaque(reinterpret_cast<unsigned>(this)) != 0u) {
        memory::FastMem::Global().Free(this, 0x1858u, nullptr);
    }
    return this;
}

namespace {

__attribute__((force_align_arg_pointer, noipa))
void* DeleteActionDeviceStorage(ActionDevice* object, unsigned* argument) {
    return object->Delete(*argument);
}

}  // namespace

void* NFS_THISCALL ActionDevice::DeleteEntry(ActionDevice*, unsigned) {
    // Keep the caller's stack word live across the callbacks in the owner.
    asm volatile(
        "lea 4(%%esp),%%eax\n\tpush %%eax\n\t.cfi_adjust_cfa_offset 4\n\t"
        "push %%ecx\n\t.cfi_adjust_cfa_offset 4\n\tcall %P0\n\t"
        "lea 8(%%esp),%%esp\n\t.cfi_adjust_cfa_offset -8\n\tret $4"
        : : "i"(&DeleteActionDeviceStorage) : "memory");
}

void* NFS_THISCALL ActionDevice::DeleteBindingInterfaceEntry(ActionDeviceInterface*, unsigned) {
    asm volatile("subl $%c0,%%ecx\n\tjmp %P1"
        : : "i"(offsetof(ActionDevice, bindingInterface)), "i"(&ActionDevice::DeleteEntry));
}

}  // namespace nfs::input

NFS_BIND_CODE(0x006287d0, nfs::input::ActionDeviceDefaultSlot1);
NFS_DIAGNOSTIC_CODE(0x006287d0, nfs::input::ActionDeviceDefaultSlot1);
