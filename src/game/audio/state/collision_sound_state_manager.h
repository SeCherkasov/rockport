#pragma once
#include "core/original.h"
#include <cstddef>
namespace nfs::audio {
// Native manager table898680. This view covers the proven fields only.
struct __attribute__((may_alias)) CollisionSoundStateManager {
    unsigned vtable;
    float elapsed;
    unsigned stepWord;
    unsigned managerKind;
    void* firstState;
    unsigned stateCount;
    unsigned char enteredWorld;
    unsigned char unk_19[3];
    CollisionSoundStateManager* Construct();
    void Destroy();
    CollisionSoundStateManager* Delete(const volatile unsigned& flags);
    void EnterWorld();
    void* GetFreeState(volatile unsigned& subjectWord);
private:
    bool HasRecentPair(void* head, void* subject, volatile unsigned& subjectWord);
    void* FindIdle(void* head);
    void* ReplaceLowerPriority(void* head, void* subject);
};
static_assert(offsetof(CollisionSoundStateManager, firstState) == 0x10);
static_assert(offsetof(CollisionSoundStateManager, enteredWorld) == 0x18);
void* NFS_THISCALL ConstructCollisionStateManager_4d9920(void*);
}
