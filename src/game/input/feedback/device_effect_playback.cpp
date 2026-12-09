#include "game/input/feedback/device_effect_entry.h"

#include "core/original.h"

#include "platform/input.h"

namespace nfs::input {
namespace {
template <class Fn>
Fn* Slot(void* object, unsigned offset) {
    const unsigned table = *static_cast<const volatile unsigned*>(object);
    return *reinterpret_cast<Fn* const volatile*>(table + offset);
}
unsigned char StatusByte(const unsigned& flags) {
    return *reinterpret_cast<const volatile unsigned char*>(&flags);
}
}  // namespace

int DeviceEffectEntry::RefreshRunning() {
    auto* const fields = static_cast<volatile DeviceEffectEntry*>(this);
    void* const attached = fields->effect;
    if (attached != nullptr) {
        unsigned flags;
        platform::input::EffectStatus(attached, &flags);
        fields->state.running = StatusByte(flags) & 1u;
    }
    return static_cast<int>(fields->state.running);
}

int DeviceEffectEntry::Start() {
    auto* const fields = static_cast<volatile DeviceEffectEntry*>(this);
    void* attached = fields->effect;
    if (attached == nullptr) {
        return 0;
    }
    int result = platform::input::StartEffect(attached, 1u, 0u);
    if (result == static_cast<int>(0x8007000cu) ||
        result == static_cast<int>(0x8007001eu) ||
        result == static_cast<int>(0x80040205u)) {
        void* const source = Slot<void* NFS_THISCALL(void*)>(this, 0x10u)(this);
        const int acquired = Slot<int NFS_THISCALL(void*)>(source, 8u)(source);
        if (acquired != 0) {
            return acquired;
        }
        attached = fields->effect;
        result = platform::input::StartEffect(attached, 1u, 0u);
    }
    if (result == 0) {
        fields->state.running = 1u;
    }
    return result;
}

int DeviceEffectEntry::Stop() {
    auto* const fields = static_cast<volatile DeviceEffectEntry*>(this);
    void* const attached = fields->effect;
    if (attached == nullptr) {
        return 0;
    }
    unsigned flags;
    const int statusResult = platform::input::EffectStatus(attached, &flags);
    if ((StatusByte(flags) & 1u) == 0u) {
        return statusResult;
    }
    void* const running = fields->effect;
    const int result = platform::input::StopEffect(running);
    if (result == 0) {
        fields->state.running = 0u;
    }
    return result;
}

}  // namespace nfs::input
