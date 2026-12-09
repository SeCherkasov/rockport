#include "game/input/feedback/device_effect_entry.h"
#include "game/input/library/input_device_vtables.h"
#include "game/input/library/input_library_memory.h"
#include "game/input/library/input_array.h"

#include "core/original.h"

#include "platform/input.h"
#include "core/original_data/shared/objects.h"

namespace nfs::input {

namespace {
unsigned char FlagsByte(const unsigned& flags) {
    return *reinterpret_cast<const volatile unsigned char*>(&flags);
}
}  // namespace

void DeviceEffectState::Initialize() {
    base.Initialize();
    auto* const fields = static_cast<volatile DeviceEffectState*>(this);
    fields->vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceEffectState);
    request.Initialize();
    fields->device = nullptr;
    fields->running = 0u;
    fields->inUse = 0u;
}

void DeviceEffectState::Destroy() {
    static_cast<volatile DeviceEffectState*>(this)->vtable =
        InputDeviceVtableAddress(InputDeviceTable::DeviceEffectState);
    base.Destroy();
}

void* DeviceEffectState::Delete(const unsigned& flags) {
    Destroy();
    if ((FlagsByte(flags) & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 0x78u);
    }
    return this;
}

void DeviceEffectEntry::Initialize() {
    state.Initialize();
    auto* const fields = static_cast<volatile DeviceEffectEntry*>(this);
    fields->effect = nullptr;
    fields->state.vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceEffectEntry);
}

void DeviceEffectEntry::Configure(void* const& deviceArgument,
                                 const void* const& requestArgument) {
    const void* const initialRequest =
        static_cast<const void* const volatile&>(requestArgument);
    void* const device = static_cast<void* const volatile&>(deviceArgument);
    state.Configure(device, initialRequest);
    const void* const freshRequest =
        static_cast<const void* const volatile&>(requestArgument);
    auto* const fields = static_cast<volatile DeviceEffectEntry*>(this);
    const unsigned table = fields->state.vtable;
    fields->effect = nullptr;
    using Recreate = void NFS_THISCALL(void*, const void*);
    (*reinterpret_cast<Recreate* const volatile*>(table + 0x18u))(
        this, freshRequest);
}

int DeviceEffectEntry::DestroyRaw() {
    auto* const fields = static_cast<volatile DeviceEffectEntry*>(this);
    void* attached = fields->effect;
    fields->state.vtable = InputDeviceVtableAddress(InputDeviceTable::DeviceEffectEntry);
    if (attached != nullptr) {
        unsigned flags;
        platform::input::EffectStatus(attached, &flags);
        if ((FlagsByte(flags) & 1u) != 0u) {
            void* const running = fields->effect;
            platform::input::StopEffect(running);
            fields->state.running = 0u;
        }
        void* const held = fields->effect;
        platform::input::ReleaseEffect(held);
    }
    attached = fields->effect;
    int rawResult = 0;
    if (attached != nullptr) {
        rawResult = __builtin_bit_cast(int, platform::input::ReleaseEffect(attached));
        fields->effect = nullptr;
    }
    state.Destroy();
    return rawResult;
}

void DeviceEffectEntry::Destroy() {
    DestroyRaw();
}

void* DeviceEffectEntry::Delete(const unsigned& flags) {
    Destroy();
    if ((FlagsByte(flags) & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 0x7cu);
    }
    return this;
}

void* DeviceEffectEntry::DeleteArrayOrObject(const unsigned& flags) {
    if ((FlagsByte(flags) & 2u) != 0u) {
        auto* const block = reinterpret_cast<unsigned*>(
            reinterpret_cast<unsigned>(this) - 4u);
        const unsigned count = *static_cast<const volatile unsigned*>(block);
        InputArrayView{reinterpret_cast<unsigned char*>(this), 0x7cu,
                       __builtin_bit_cast(int, count)}
            .DestroyElements(&Release_7f2f16);
        if ((FlagsByte(flags) & 1u) != 0u) {
            InputLibraryMemory::Free(block);
        }
        return block;
    }
    Destroy();
    if ((FlagsByte(flags) & 1u) != 0u) {
        InputLibraryMemory::FreeSized(this, 0x7cu);
    }
    return this;
}

}  // namespace nfs::input
