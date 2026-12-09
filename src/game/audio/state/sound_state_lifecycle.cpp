#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/sound_state_manager.h"

#include "core/original.h"
#include "platform/runtime_cleanup.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
namespace {
using Word = unsigned __attribute__((may_alias));
void StoreBits(float& target, unsigned word) {
    *reinterpret_cast<volatile Word*>(&target) = word;
}
}

namespace {
// Completed triggers are counted explicitly: a failing constructor never
// releases its unfinished sample buffer (0x004b1110, native states 0..4).
struct StateLifetime {
    SoundStateManager* manager;
    volatile int completed;
};

void DestroyStateTrigger(void* payload) {
    auto& lifetime = *static_cast<StateLifetime*>(payload);
    const int index = lifetime.completed - 1;
    lifetime.completed = index;
    lifetime.manager->triggers[index].samples.Destroy();
}

void UnwindStateTriggers(void* payload) {
    auto& lifetime = *static_cast<StateLifetime*>(payload);
    if (lifetime.completed > 0) {
        platform::RunWithRuntimeCleanup(DestroyStateTrigger, UnwindStateTriggers, payload);
    } else if (lifetime.completed == 0) {
        lifetime.completed = -1;
        lifetime.manager->vtable = NFS_AT(soundObjectBaseDispatch);
    }
}

void ConstructStateTriggers(void* payload) {
    auto& lifetime = *static_cast<StateLifetime*>(payload);
    auto& manager = *lifetime.manager;
    manager.vtable = NFS_AT(rdata_00896AD4, 0x10);
    // Embedded construction publishes active after the timer words; the
    // standalone trigger constructor publishes it before them.
    for (auto& trigger : manager.triggers) {
        trigger.samples.InitializeEmpty();
        StoreBits(trigger.releaseThreshold, 0);
        StoreBits(trigger.activationDelay, 0);
        StoreBits(trigger.activationThreshold, 0);
        StoreBits(trigger.releaseDelay, 0);
        StoreBits(trigger.delayRemaining, 0xbf800000u);
        StoreBits(trigger.holdRemaining, 0xbf800000u);
        StoreBits(trigger.lastValue, 0xbf800000u);
        StoreBits(trigger.gain, 0x3f800000u);
        static_cast<volatile SoundStateTrigger*>(&trigger)->active = 0;
        lifetime.completed = lifetime.completed + 1;
    }
    manager.stateChanged = 0;
    manager.currentState = 0;
    manager.previousState = 0;
    manager.stateTimestampBits = 0;
    manager.owner = nullptr;
    lifetime.completed = -1;
}

void DestroyStateTriggers(void* payload) {
    auto& lifetime = *static_cast<StateLifetime*>(payload);
    lifetime.manager->vtable = NFS_AT(rdata_00896AD4, 0x10);
    for (int index = 5; index != 0; --index) DestroyStateTrigger(payload);
}
}

SoundStateManager* SoundStateManager::Construct() {
    StateLifetime lifetime{this, 0};
    platform::RunWithRuntimeCleanup(ConstructStateTriggers, UnwindStateTriggers, &lifetime);
    return this;
}

void SoundStateManager::Destroy() {
    StateLifetime lifetime{this, 5};
    platform::RunWithRuntimeCleanup(DestroyStateTriggers, UnwindStateTriggers, &lifetime);
}

}  // namespace nfs::audio
