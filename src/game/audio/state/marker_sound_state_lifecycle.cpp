#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/marker_sound_state_manager.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/original_data/objects.h"
#include "core/original_data/shared/objects.h"

namespace nfs::audio {
void* NFS_THISCALL CSTATEMGR_Base_CreateState(void*, unsigned, unsigned);

namespace {

__attribute__((noipa, optimize("no-omit-frame-pointer")))
void OpenMarkerState(void* state) {
    // Native4E606B captures the table, then publishes its pending one-word
    // Open packet before reading the virtual target. The target owns RET4.
    asm volatile(
        "mov %[state],%%ecx\n\t"
        "mov (%%ecx),%%eax\n\t"
        "push $1\n\t"
        "call *4(%%eax)"
        : : [state] "m"(state)
        : "eax", "ecx", "edx", "cc", "memory", "st", "st(1)", "st(2)",
          "st(3)", "st(4)", "st(5)", "st(6)", "st(7)");
}

}  // namespace

MarkerSoundStateManager* MarkerSoundStateManager::Construct() {
    auto* const fields = static_cast<volatile MarkerSoundStateManager*>(this);
    fields->managerKind = 0;
    fields->stateCount = 0;
    fields->elapsed = 0;
    fields->stepWord = 0;
    fields->enteredWorld = 0;
    fields->firstState = nullptr;
    fields->vtable = NFS_AT_INT(rdata_008985D0, 0xf0);
    fields->countdown = 4;
    return this;
}

void MarkerSoundStateManager::Destroy() {
    static_cast<volatile MarkerSoundStateManager*>(this)->vtable =
        NFS_AT_INT(soundObjectBaseDispatch);
}

MarkerSoundStateManager* MarkerSoundStateManager::Delete(
        const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) {
        Free(this);
    }
    return this;
}

void MarkerSoundStateManager::EnterWorld() {
    for (unsigned remaining = 6; remaining != 0; --remaining) {
        void* const state = CSTATEMGR_Base_CreateState(this, 0, 1);
        OpenMarkerState(state);
    }
    static_cast<volatile MarkerSoundStateManager*>(this)->enteredWorld = 1;
}

}  // namespace nfs::audio
