#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// Native table8986A0; its original class name is not established.
// The view covers the shared manager fields; allocation remains the caller's.
struct __attribute__((may_alias)) SoundStateManager8986A0 {
    unsigned vtable;
    float elapsed;
    unsigned stepWord;
    unsigned managerKind;
    void* firstState;
    unsigned stateCount;
    unsigned char enteredWorld;
    unsigned char unk_19[3];

    SoundStateManager8986A0* Construct();
    void Destroy();
    SoundStateManager8986A0* Delete(const volatile unsigned& flags);
    void EnterWorld();

private:
    void* CreateOpenedState();
    void ActivateState(void* state);
};
static_assert(offsetof(SoundStateManager8986A0, firstState) == 0x10);
static_assert(offsetof(SoundStateManager8986A0, enteredWorld) == 0x18);

void* NFS_THISCALL ConstructStateManager_4d9b80(void*);

}  // namespace nfs::audio
