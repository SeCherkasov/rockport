#pragma once
#include "core/original.h"
#include <cstddef>
namespace nfs::audio {
// Native table898660. These fields cover the manager's proven layout;
// this owner does not allocate or infer a larger containing object.
struct __attribute__((may_alias)) PlayerCarSoundStateManager {
    unsigned vtable;
    float elapsed;
    unsigned unk_08;
    unsigned settingsKey;
    void* firstState;
    unsigned stateCount;
    unsigned char enteredWorld;
    unsigned char unk_19[3];

    PlayerCarSoundStateManager* Construct();
    void Destroy();
    PlayerCarSoundStateManager* Delete(const volatile unsigned& flags);
    void EnterWorld();
    bool ChainIsUnnamed();
private:
    unsigned SelectStateFlags();
    void CreatePlayerStates(unsigned flags);
};
static_assert(offsetof(PlayerCarSoundStateManager, firstState) == 0x10);
static_assert(offsetof(PlayerCarSoundStateManager, enteredWorld) == 0x18);
void* NFS_THISCALL ConstructPlayerCarStateManager_4d9740(void*);
}
