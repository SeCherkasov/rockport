#include "game/input/bindings/action_binding_storage.h"
#include "game/memory/allocation/memory_allocator.h"
#include "game/input/bindings/pad_registrations.h"
#include "platform/imports.h"
#include "game/input/devices/device_manager.h"
#include "game/input/devices/device_runtime_slots.h"

#include "core/fill.h"
#include "core/opaque.h"
#include "core/original.h"
#include "game/init/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {
namespace {

template <class T>
volatile T& GlobalValue(unsigned address) {
    return *reinterpret_cast<volatile T*>(address);
}

template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    const unsigned table = *static_cast<const volatile unsigned*>(object);
    return *reinterpret_cast<Fn* const volatile*>(table + offset);
}

DeviceRegistrationPrefix* FirstPad() {
    return PadRegistrations::Global().slots[0];
}

struct alignas(8) ProbeFrame {
    unsigned char record[0x13c];
    unsigned char unk_13c[4];
    char packed[0x104];
    unsigned char unk_244[4];
    unsigned short wide[0x104];
};
static_assert(sizeof(ProbeFrame) == 0x450);
static_assert(offsetof(ProbeFrame, packed) == 0x140);
static_assert(offsetof(ProbeFrame, wide) == 0x248);

}  // namespace

ActionBindingTable& ActionBindingTable::Global() {
    return actionBindingStorage.table;
}

void ActionBindingTable::ResetFromTemplate() {
    CopyWords(this, OpaqueAt<const void>(DefaultActionBindingsAddress()), 0x3dcu);
}

void DeviceRegistry::Initialize() {
    ActionBindingTable::Global().ResetFromTemplate();
    for (auto& pad : PadRegistrations::Global().slots) {
        pad = nullptr;
    }
    DeviceManagerDescription description;
    description.unk_04 = 0u;
    description.context = nullptr;
    description.effectEntryCount = 0u;
    const unsigned context = reinterpret_cast<unsigned>(static_cast<::nfs::memory::MemoryAllocator* volatile&>(
        ::nfs::memory::SharedAllocatorPublication()));
    description.eventCapacity = 0x20u;
    description.unk_00 = context;
    using RegisterCallback = int(void*, void*, void*);
    description.onDevice = CodeAt<RegisterCallback>(0x006283d0u);
    DeviceManager* const dispatcher = DeviceManager::Instance(&description);
    ActionDispatcher() = dispatcher;
    dispatcher->state.AddRef();
}

unsigned DeviceRegistry::RegisterDevice(DeviceRegistrationPrefix* device) {
    const unsigned kind = static_cast<volatile DeviceRegistrationPrefix*>(device)->kind;
    if (kind == 1u) {
        RegisteredKeyboard() = device;
        return kind;
    }
    if (kind == 2u) {
        KindTwoInputDevice() = device;
        return 1u;
    }
    const unsigned count = GlobalValue<unsigned>(NFS_AT(bss_009203B8));
    PadRegistrations::Global().slots[count] = device;
    GlobalValue<unsigned>(NFS_AT(bss_009203B8)) = count + 1u;
    return 1u;
}

unsigned DeviceRegistry::DeviceHandleForKind(unsigned kind) {
    DeviceRegistrationPrefix* device = RegisteredKeyboard();
    if (device == nullptr || kind != 1u) {
        device = FirstPad();
        if (device == nullptr || kind != 3u) {
            return 0u;
        }
    }
    return reinterpret_cast<unsigned>(
        static_cast<volatile DeviceRegistrationPrefix*>(device)->platformDevice);
}

const char* DeviceRegistry::NameForKind(unsigned kind) {
    unsigned device = 0u;
    if (kind == 1u) {
        device = reinterpret_cast<unsigned>(RegisteredKeyboard());
    } else if (kind == 3u) {
        device = reinterpret_cast<unsigned>(FirstPad());
    }
    if (device == 0u || device + 4u == 0u) {
        return reinterpret_cast<const char*>(NFS_AT(sharedZeroSentinel));
    }
    return reinterpret_cast<const char*>(device + 0x114u);
}

void DeviceRegistry::DrainEvents() {
    DeviceManager* dispatcher = ActionDispatcher();
    dispatcher->state.Poll();
    do {
        dispatcher = ActionDispatcher();
    } while (dispatcher->state.NextEvent() != nullptr);
}

bool DeviceRegistry::HasRegisteredGamepad() {
    return FirstPad() != nullptr;
}

unsigned char DeviceRegistry::HasPadObjects() {
    unsigned char found = 0u;
    DeviceRegistrationPrefix* const owner = FirstPad();
    if (owner == nullptr) {
        return found;
    }
    void* const device =
        static_cast<volatile DeviceRegistrationPrefix*>(owner)->platformDevice;
    using Enumerate = long NFS_STDCALL(void*, unsigned, unsigned char*, unsigned);
    Slot<Enumerate>(device, 0x10u)(device, CodeAddress(0x00627ba0u), &found, 0x10u);
    return found;
}

void DeviceRegistry::ProbePadNameSuffix() {
    DeviceRegistrationPrefix* const owner = FirstPad();
    GlobalValue<unsigned char>(NFS_AT(bss_009203BC)) = 0u;
    if (owner == nullptr) {
        return;
    }
    void* const device =
        static_cast<volatile DeviceRegistrationPrefix*>(owner)->platformDevice;
    ProbeFrame frame;
    FillWords(frame.record, 0u, 0x4fu);
    using AliasWord __attribute__((may_alias)) = unsigned;
    *reinterpret_cast<AliasWord*>(frame.record) = 0x13cu;
    using ObjectInfo = int NFS_STDCALL(void*, void*, unsigned, unsigned);
    if (Slot<ObjectInfo>(device, 0x38u)(device, frame.record, 4u, 2u) != 0) {
        return;
    }
    FillWords(frame.wide, 0u, 0x82u);
    using Widen = int NFS_STDCALL(unsigned, unsigned, const char*, int,
                                  unsigned short*, int);
    Widen* const widen = GlobalValue<Widen*>(NFS_IMPORT_AT(MultiByteToWideChar));
    widen(0u, 0u, reinterpret_cast<const char*>(frame.record + 0x20), -1,
          frame.wide, 0x104);
    using Pack = unsigned(char*, int, const unsigned short*);
    CodeAt<Pack>(0x0057e8a0u)(frame.packed, 0x104, frame.wide);
    using Length = unsigned(const char*);
    const unsigned length = CodeAt<Length>(0x00460c50u)(frame.packed);
    const unsigned last = reinterpret_cast<unsigned>(&frame) + 0x140u + length - 1u;
    if (*reinterpret_cast<const volatile unsigned char*>(last) == '0') {
        GlobalValue<unsigned char>(NFS_AT(bss_009203BC)) = 1u;
    }
}

}  // namespace nfs::input
