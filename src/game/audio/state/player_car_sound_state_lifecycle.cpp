#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/player_car_sound_state_detail.h"
#include "game/audio/legacy/audiomem.h"
#include "game/audio/banks/aems_manager.h"
namespace nfs::audio {
using namespace playerstatedetail;
PlayerCarSoundStateManager* PlayerCarSoundStateManager::Construct() {
    settingsKey = 0;
    stateCount = 0;
    elapsed = 0;
    unk_08 = 0;
    enteredWorld = 0;
    firstState = nullptr;
    vtable = NFS_AT_INT(rdata_008985D0, 0x90);
    return this;
}
void PlayerCarSoundStateManager::Destroy() {
    static_cast<volatile PlayerCarSoundStateManager*>(this)->vtable =
        NFS_AT_INT(soundObjectBaseDispatch);
}
PlayerCarSoundStateManager* PlayerCarSoundStateManager::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags) & 1u) != 0) Free(this);
    return this;
}
bool PlayerCarSoundStateManager::ChainIsUnnamed() {
    void* state = reinterpret_cast<void*>(Word(this, 0x10));
    if (state == nullptr) return true;
    // Native captures the ring head once for the whole chain traversal.
    PendingLoadNode* const ring = static_cast<volatile AemsManager*>(AemsManager::Global())->pending.head;
    do {
        auto* entry = static_cast<volatile PendingLoadNode*>(ring)->next;
        while (entry != ring) {
            void* const named = reinterpret_cast<void*>(Word(entry, 0x28));
            if (named != nullptr && Word(named, 0x14) == reinterpret_cast<unsigned>(state)) return false;
            entry = reinterpret_cast<PendingLoadNode*>(Word(entry));
        }
        state = reinterpret_cast<void*>(Word(state, 4));
    } while (state != nullptr);
    return true;
}
}
