#pragma once
#if defined(__x86_64__)
#include "game/audio/state/sound_state_computation.h"
namespace nfs::audio {
struct SoundStateManager : SoundStateRuntime {
    void Update(unsigned elapsedBits);
    void ReadinessFlags(char*) const;
    void SelectState();
    void PushState(unsigned);
};
}
#else

#include "core/original.h"

#include "game/audio/state/sound_state_trigger.h"

namespace nfs::audio {

// Known prefix of the AI vehicle sound state owner.
struct __attribute__((may_alias)) SoundStateManager {
    unsigned vtable;
    SoundStateTrigger triggers[5];
    void* owner;
    unsigned currentState;
    unsigned previousState;
    unsigned char stateChanged;
    unsigned char unk_18d[3];
    unsigned stateTimestampBits;

    // Semantic deletion borrows the flags cell through the destructor call.
    static SoundStateManager* Delete(SoundStateManager* self, const volatile unsigned& flags)
        __attribute__((force_align_arg_pointer, noipa));
    static void ReleaseOwned(SoundStateManager* self) __attribute__((noipa));
    static SoundStateManager* NFS_THISCALL DeleteNative(SoundStateManager* self, unsigned flags)
        __attribute__((force_align_arg_pointer, noipa,
                       optimize("no-optimize-sibling-calls")));

    SoundStateManager* Construct();
    void Initialize(unsigned ownerWord);
    void Destroy();
    void Update(unsigned elapsedBits);
    void ReadinessFlags(char* result) const;
    void SelectState();
    void PushState(unsigned state);
};

static_assert(sizeof(SoundStateManager) == 0x194);
static_assert(offsetof(SoundStateManager, triggers) == 0x04);
static_assert(offsetof(SoundStateManager, owner) == 0x180);
static_assert(offsetof(SoundStateManager, currentState) == 0x184);
static_assert(offsetof(SoundStateManager, previousState) == 0x188);
static_assert(offsetof(SoundStateManager, stateChanged) == 0x18c);
static_assert(offsetof(SoundStateManager, stateTimestampBits) == 0x190);

}  // namespace nfs::audio
#endif
