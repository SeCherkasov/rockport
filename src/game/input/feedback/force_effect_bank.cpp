#include "game/input/feedback/force_effect_bank.h"
#include "game/input/diagnostics/input_diagnostics.h"

#include "platform/input.h"

namespace nfs::input {
namespace {

unsigned SlotOffset(int channel, int effect) {
    return (static_cast<unsigned>(effect) +
            static_cast<unsigned>(channel) * 8u) * 4u;
}

}  // namespace

volatile unsigned& ForceEffectBank::StartedFlag(int channel, int effect) {
    return *reinterpret_cast<volatile unsigned*>(
        reinterpret_cast<unsigned>(this) + SlotOffset(channel, effect));
}

void* volatile& ForceEffectBank::Effect(int channel, int effect) {
    return *reinterpret_cast<void* volatile*>(
        reinterpret_cast<unsigned>(this) + 0x40u +
        SlotOffset(channel, effect));
}

void* const volatile& ForceEffectBank::Effect(int channel, int effect) const {
    return *reinterpret_cast<void* const volatile*>(
        reinterpret_cast<unsigned>(this) + 0x40u +
        SlotOffset(channel, effect));
}

long ForceEffectBank::Start(int channel, int effect, void** device) {
    if (Effect(channel, effect) == nullptr) {
        InputDiagnostics::WriteDebugLine(
            "ERROR: Trying to start force effect on channel %d "
            "but we have an invalid effectid\n", channel);
        return 0;
    }
    void* const acquiredDevice = *static_cast<void* volatile*>(device);
    const long acquired = ::nfs::platform::input::AcquireDevice(acquiredDevice);
    if (acquired < 0) {
        return acquired;
    }
    void* const instance = Effect(channel, effect);
    const long result = ::nfs::platform::input::StartEffect(instance, 1u, 0u);
    if (result < 0) {
        InputDiagnostics::WriteDebugLine(
            "ERROR: Failed to start force effect on channel %d\n", channel);
        return result;
    }
    StartedFlag(channel, effect) = 1u;
    return result;
}

long ForceEffectBank::Stop(int channel, int effect, void** device) {
    if (StartedFlag(channel, effect) == 0) {
        return 0;
    }
    if (Effect(channel, effect) == nullptr) {
        InputDiagnostics::WriteDebugLine(
            "ERROR: Trying to stop force effect on channel %d "
            "but we have an invalid effectid\n", channel);
        return 0;
    }
    void* const acquiredDevice = *static_cast<void* volatile*>(device);
    ::nfs::platform::input::AcquireDevice(acquiredDevice);
    void* const instance = Effect(channel, effect);
    const long result = ::nfs::platform::input::StopEffect(instance);
    if (result < 0) {
        InputDiagnostics::WriteDebugLine(
            "ERROR: Failed to stop force effect on channel %d\n", channel);
        return result;
    }
    StartedFlag(channel, effect) = 0u;
    return result;
}

long ForceEffectBank::Unload(int channel, int effect, void** device) {
    if (Effect(channel, effect) == nullptr) {
        InputDiagnostics::WriteDebugLine(
            "ERROR: Trying to unload force effect on channel %d "
            "but we have an invalid effectid\n", channel);
        return 0;
    }
    void* const acquiredDevice = *static_cast<void* volatile*>(device);
    ::nfs::platform::input::AcquireDevice(acquiredDevice);
    void* const instance = Effect(channel, effect);
    const long result = ::nfs::platform::input::UnloadEffect(instance);
    if (result < 0) {
        InputDiagnostics::WriteDebugLine(
            "ERROR: Failed to unload force effect on channel %d\n", channel);
        return result;
    }
    Effect(channel, effect) = nullptr;
    StartedFlag(channel, effect) = 0u;
    return result;
}

int ForceEffectBank::IsPlaying(int channel, int effect) const {
    void* const instance = Effect(channel, effect);
    if (instance == nullptr) {
        return 0;
    }
    unsigned status = 0;
    if (::nfs::platform::input::EffectStatus(instance, &status) < 0) {
        return 0;
    }
    return status == 1u ? 1 : 0;
}

void ForceEffectBank::Release() {
    for (unsigned offset = 0x40u; offset != 0x80u; offset += 4u) {
        auto* const slot = reinterpret_cast<void* volatile*>(
            reinterpret_cast<unsigned>(this) + offset);
        void* const instance = *slot;
        if (instance != nullptr) {
            ::nfs::platform::input::ReleaseEffect(instance);
            *slot = nullptr;
        }
    }
}

}  // namespace nfs::input
