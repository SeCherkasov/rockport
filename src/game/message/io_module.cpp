#include "game/time/published_clock_ticks.h"
#include "game/message/io_module.h"
#include "game/runtime/exit_registry.h"

#include <new>
#include "core/hook.h"
#include "core/original_data/copy.h"
#include "game/input/replay/session.h"
#include "game/message/queues/actionqueue.h"
#include "game/message/queues/registry.h"
#include "game/message/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::message {
namespace {
#ifndef NFS_ORIGINAL_ADDRESS_CONTRACT
// Acquire starts the original singleton's lifetime in this storage.
struct alignas(InputModule) InputModuleStorage {
    unsigned char bytes[sizeof(InputModule)];
};
static_assert(sizeof(InputModuleStorage) == 0x50);
NFS_COPY_BSS(0x00920DE0)
constinit InputModuleStorage NFS_COPY_NAME(inputModuleStorage){};
NFS_COPY_ALIAS(bss_00920DE0, inputModuleStorage, 0);
NFS_COPY_ALIAS(bss_00920DE4, inputModuleStorage, 4);
NFS_COPY_ALIAS(bss_00920E28, inputModuleStorage, 0x48);
NFS_COPY_ALIAS(bss_00920E2C, inputModuleStorage, 0x4c);
#endif

template <class T>
T& Global(unsigned address) {
    return *reinterpret_cast<T*>(address);
}
template <class T>
T& At(void* object, unsigned offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<unsigned>(object) + offset);
}
template <class Fn>
Fn* DeviceMethod(void* device, unsigned offset) {
    return At<Fn*>(*static_cast<void**>(device), offset);
}
using AskDevice = unsigned char NFS_THISCALL(void* device);
using TickDevice = void NFS_THISCALL(void* device);
using DeleteDevice = void NFS_THISCALL(void* device, int flags);
using DeviceCount = int NFS_THISCALL(void* device);
unsigned SlotBit(int index) {
    return 1u << (static_cast<unsigned>(index) & 31u);
}
}  // namespace

InputModule* InputModule::Acquire() {
    constexpr auto kFlags = NFS_DATA_LOCATION(bss_00920E30);
#ifdef NFS_ORIGINAL_ADDRESS_CONTRACT
    auto* module = reinterpret_cast<InputModule*>(NFS_AT(bss_00920DE0));
#else
    auto* module = reinterpret_cast<InputModule*>(inputModuleStorage.bytes);
#endif
    const unsigned flags = Global<unsigned>(NFS_LOCATION_ADDRESS(kFlags));
    if ((flags & 1u) == 0u) {
        // Start lifetime without changing untouched padding or device slots.
        module = ::new (module) InputModule;
        module->enabled = 0;
        module->count = 0;
        module->refused = 0;
        const unsigned clock = Global<unsigned>(NFS_AT(publishedWallClockTicks));
        Global<unsigned>(NFS_LOCATION_ADDRESS(kFlags)) = flags | 1u;
        module->lastClock = clock;
        // Preserve the static-init boundary and empty callback identity.
        ::nfs::runtime::ExitRegistry::RegisterAtExit(CodeAddress<void (*)()>(0x0088e5e0u));
    }
    return module;
}
void*& InputModule::DeviceSlot(int index) {
    return At<void*>(this, 8u + static_cast<unsigned>(index) * 4u);
}
void* InputModule::DeviceAt(int index) { return DeviceSlot(index); }
void InputModule::SetEnabled(unsigned char value) { enabled = value; }
void InputModule::TickDevices() {
    for (int index = 0; index < count; ++index) {
        void* const device = DeviceSlot(index);
        if (device != nullptr) DeviceMethod<TickDevice>(device, 0x10)(device);
    }
}
void InputModule::ClearDevices() {
    for (int index = 0; index < count; ++index) {
        void*& slot = DeviceSlot(index);
        void* const device = slot;
        if (device != nullptr) {
            DeviceMethod<DeleteDevice>(device, 0)(device, 1);
            slot = nullptr;
        }
    }
    count = 0;
}
bool InputModule::AnyActivity() {
    for (int index = 0; index < count; ++index) {
        void* const device = DeviceSlot(index);
        if (device == nullptr || !DeviceMethod<AskDevice>(device, 4)(device)) continue;
        if (DeviceMethod<AskDevice>(device, 0x28)(device)) return true;
    }
    return false;
}
unsigned char InputModule::PublishSlotChanges() {
    ActionQueue** const table = ActionQueueRegistry::Current().Begin();
    const unsigned queueCount = ActionQueueRegistry::Current().Count();
    unsigned present = 0;
    for (unsigned index = 0; index < queueCount; ++index) {
        ActionQueue* const queue = table[index];
        const int slot = queue->port;
        if (slot < 0 || DeviceSlot(slot) == nullptr || queue->liveInput == 0) continue;
        if (slot < 0 || static_cast<int>(queue->enabled) <= 0) continue;
        present |= SlotBit(slot);
    }
    unsigned nextRefused = 0;
    for (int index = 0; index < count; ++index) {
        void* const device = DeviceSlot(index);
        if (device != nullptr && DeviceMethod<AskDevice>(device, 4)(device) == 0) {
            nextRefused |= SlotBit(index);
        }
    }
    const bool anyPresent = present != 0;
    const bool agreeing = (nextRefused & present) == 0;
    const bool changed = anyPresent && (((refused & present) == 0) != agreeing);
    unsigned live[3];
    unsigned raise[3];
    unsigned drop[3];
    auto& registry = ActionQueueRegistry::Current();
    // Callbacks can register a queue and move the pointer table.
    for (unsigned index = 0; index < registry.Count(); ++index) {
        ActionQueue* const queue = registry.Begin()[index];
        const int slot = queue->port;
        if (slot >= 0 && DeviceSlot(slot) != nullptr) {
            if (changed && static_cast<int>(queue->enabled) > 0 && slot >= 0) {
                live[0] = 0x89;
                live[1] = static_cast<unsigned>(slot);
                live[2] = 0;
                queue->Accept({live});
            }
            // Accept may change port; the mask still uses the captured slot.
            const int kept = queue->port;
            if ((nextRefused & SlotBit(slot)) != 0) {
                if (kept >= 0 && queue->deviceActive != 0) {
                    raise[0] = 0x88;
                    raise[1] = static_cast<unsigned>(kept);
                    raise[2] = 0;
                    queue->Accept({raise});
                }
            } else if (kept >= 0 && queue->deviceActive != 1) {
                drop[0] = 0x87;
                drop[1] = static_cast<unsigned>(kept);
                drop[2] = 0;
                queue->Accept({drop});
            }
        }
    }
    if (changed) {
        int index = 0;
        unsigned step = 0;
        while (index < count) {
            void* const device = DeviceSlot(index);
            if (device != nullptr) {
                int turn = 0;
                if (DeviceMethod<DeviceCount>(device, 0x14)(device) > 0) {
                    do {
                        // The original uses device index, not turn, for both
                        // this test and the address. Repeated stores remain.
                        if (static_cast<int>(step) >= 0 &&
                            index < DeviceMethod<DeviceCount>(device, 0x14)(device)) {
                            const unsigned address = At<unsigned>(device, 0x18) + step;
                            if (address != 0) {
                                *At<unsigned*>(reinterpret_cast<void*>(address), 12) = 0;
                            }
                        }
                        ++turn;
                    } while (turn < DeviceMethod<DeviceCount>(device, 0x14)(device));
                }
            }
            ++index;
            step += 0x10u;
        }
    }
    refused = nextRefused;
    return anyPresent && !agreeing ? 1 : 0;
}
void InputModule::StepQueues() {
    if (AnyActivity()) lastClock = Global<unsigned>(NFS_AT(publishedWallClockTicks));
    const bool live = PublishSlotChanges() != 0;
    auto& registry = ActionQueueRegistry::Current();
    // Callbacks can register a queue and move the pointer table.
    for (unsigned index = 0; index < registry.Count(); ++index) {
        ActionQueue* const queue = registry.Begin()[index];
        if (live && (queue->liveInput == 0 || queue->port < 0)) continue;
        queue->PollInput();
    }
}
void InputModule::Update() {
    if (enabled == 0) return;
    ActionQueue::Replay();
    if (!replay::CurrentSession().IsPlaying()) {
        TickDevices();
        StepQueues();
    }
    if (!replay::CurrentSession().IsPlaying()) {
        replay::CurrentSession().Record(0xffffffffu, 8, 2u);
    }
    Global<unsigned char>(NFS_AT(bss_0092038A)) = 0;
}
void NFS_THISCALL StoreIOModuleByte(InputModule* self, unsigned char value) {
    self->SetEnabled(value);
}
}  // namespace nfs::message

namespace nfs::frontend {
void* AcquireSharedRecord_634370() { return message::InputModule::Acquire(); }
}
namespace nfs::init {
void NFS_THISCALL TickAll_6279b0(void* self) {
    static_cast<message::InputModule*>(self)->TickDevices();
}
void NFS_THISCALL Clear_6279e0(void* self) {
    static_cast<message::InputModule*>(self)->ClearDevices();
}
bool NFS_THISCALL Any_627a20(void* self) {
    return static_cast<message::InputModule*>(self)->AnyActivity();
}
unsigned char NFS_THISCALL PublishSlotChanges_644e40(void* self) {
    return static_cast<message::InputModule*>(self)->PublishSlotChanges();
}
void NFS_THISCALL Step_6450c0(void* self) {
    static_cast<message::InputModule*>(self)->StepQueues();
}
void NFS_THISCALL Update_645ec0(void* self) {
    static_cast<message::InputModule*>(self)->Update();
}
}

NFS_BIND_CODE(0x00627970, nfs::message::StoreIOModuleByte);
NFS_DIAGNOSTIC_CODE(0x00627970, nfs::message::StoreIOModuleByte);
NFS_BIND_CODE(0x00634370, nfs::frontend::AcquireSharedRecord_634370);
NFS_DIAGNOSTIC_CODE(0x00634370, nfs::frontend::AcquireSharedRecord_634370);
NFS_BIND_CODE(0x006279b0, nfs::init::TickAll_6279b0);
NFS_DIAGNOSTIC_CODE(0x006279b0, nfs::init::TickAll_6279b0);
NFS_BIND_CODE(0x006279e0, nfs::init::Clear_6279e0);
NFS_DIAGNOSTIC_CODE(0x006279e0, nfs::init::Clear_6279e0);
NFS_BIND_CODE(0x00627a20, nfs::init::Any_627a20);
NFS_DIAGNOSTIC_CODE(0x00627a20, nfs::init::Any_627a20);
NFS_BIND_CODE(0x00644e40, nfs::init::PublishSlotChanges_644e40);
NFS_DIAGNOSTIC_CODE(0x00644e40, nfs::init::PublishSlotChanges_644e40);
NFS_BIND_CODE(0x006450c0, nfs::init::Step_6450c0);
NFS_DIAGNOSTIC_CODE(0x006450c0, nfs::init::Step_6450c0);
NFS_BIND_CODE(0x00645ec0, nfs::init::Update_645ec0);
NFS_DIAGNOSTIC_CODE(0x00645ec0, nfs::init::Update_645ec0);
