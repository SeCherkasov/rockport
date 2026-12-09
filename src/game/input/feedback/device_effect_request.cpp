#include "game/memory/pools/platform_block_transfers.h"
#include "game/input/feedback/device_effect_entry.h"

#include "core/original.h"


namespace nfs::input {

void DeviceEffectRequest::Initialize() {
    auto* const fields = static_cast<volatile DeviceEffectRequest*>(this);
    fields->triggerButton = 0xffffffffu;
    fields->triggerRepeat = 0xffffffffu;
    fields->gain = 0x2710u;
    fields->magnitude = 0x2710u;
    fields->axisCount = 2u;
    fields->axes[2] = 2u;
    fields->kind = 1u;
    fields->duration = 0xf4240u;
    fields->samplePeriod = 0u;
    fields->unk_10 = 0u;
    fields->coordinateMode = 1u;
    fields->axes[0] = 0u;
    fields->axes[1] = 1u;
    fields->directions[0] = 0u;
    fields->directions[1] = 0u;
    fields->directions[2] = 0u;
    fields->attackLevel = 0u;
    fields->attackTime = 0u;
    fields->fadeLevel = 0u;
    fields->fadeTime = 0u;
    // The kind-specific payload is deliberately left untouched.
}

void DeviceEffectRequest::CopyFrom(const DeviceEffectRequest* source) {
    // Copy representations one native DWORD at a time, including unspecified
    // payload bytes. The fence keeps overlapping forward copies interleaved.
    auto* destination = reinterpret_cast<unsigned char*>(this);
    auto* input = reinterpret_cast<const unsigned char*>(source);
    for (unsigned offset = 0; offset != 0x68u; offset += 4u) {
        __builtin_memcpy(destination + offset, input + offset, 4u);
        __atomic_signal_fence(__ATOMIC_SEQ_CST);
    }
}

void DeviceEffectState::Configure(void* const& deviceArgument,
                                  const void* const& requestArgument) {
    const void* const sourceRequest =
        static_cast<const void* const volatile&>(requestArgument);
    void* const sourceDevice = static_cast<void* const volatile&>(deviceArgument);
    auto* const fields = static_cast<volatile DeviceEffectState*>(this);
    fields->running = 0u;
    fields->device = sourceDevice;
    request.CopyFrom(static_cast<const DeviceEffectRequest*>(sourceRequest));
    fields->inUse = 1u;
}

void DeviceEffectState::MarkUnused() {
    static_cast<volatile DeviceEffectState*>(this)->inUse = 0u;
}

unsigned DeviceEffectState::ReadRunning() const {
    return static_cast<const volatile DeviceEffectState*>(this)->running;
}

void* DeviceEffectState::ReadDevice() const {
    return static_cast<const volatile DeviceEffectState*>(this)->device;
}

void DeviceEffectState::CopyRequest(void* target) const {
    if (target != nullptr) {
        ::nfs::memory::PlatformBlockTransfers::Copy(target, &request, 0x68u);
    }
}

}  // namespace nfs::input
