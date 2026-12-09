#include "core/original_data/shared/animation_audio_dispatch/objects.h"
#include "game/audio/state/collision_sound_state_detail.h"
#include "game/audio/legacy/audiomem.h"
namespace nfs::audio {
CollisionSoundStateManager* CollisionSoundStateManager::Construct() {
    auto* const fields=static_cast<volatile CollisionSoundStateManager*>(this);
    fields->managerKind=0;
    fields->stateCount=0;
    fields->elapsed=0;
    fields->stepWord=0;
    fields->enteredWorld=0;
    fields->firstState=nullptr;
    fields->vtable=NFS_AT_INT(rdata_008985D0,0xb0);
    return this;
}
void CollisionSoundStateManager::Destroy() {
    static_cast<volatile CollisionSoundStateManager*>(this)->vtable=NFS_AT_INT(soundObjectBaseDispatch);
}
CollisionSoundStateManager* CollisionSoundStateManager::Delete(const volatile unsigned& flags) {
    Destroy();
    if ((*reinterpret_cast<const volatile unsigned char*>(&flags)&1u)!=0) Free(this);
    return this;
}
}
