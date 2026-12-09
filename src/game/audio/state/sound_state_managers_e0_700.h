#pragma once

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {

// Proven module1/module11 manager layouts. Original class names are unknown.
struct __attribute__((may_alias)) SoundStateManager8986E0 {
    unsigned vtable;
    float elapsed;
    unsigned stepWord;
    unsigned managerKind;
    void* firstState;
    unsigned stateCount;
    unsigned char enteredWorld;
    unsigned char unk_19[3];

    SoundStateManager8986E0* Construct();
    void Destroy();
    SoundStateManager8986E0* Delete(const volatile unsigned& flags);
    void EnterWorld();
};

struct __attribute__((may_alias)) SoundStateManager898700 {
    unsigned vtable;
    float elapsed;
    unsigned stepWord;
    unsigned managerKind;
    void* firstState;
    unsigned stateCount;
    unsigned char enteredWorld;
    unsigned char unk_19[3];

    SoundStateManager898700* Construct();
    void Destroy();
    SoundStateManager898700* Delete(const volatile unsigned& flags);
    void EnterWorld();
};

static_assert(sizeof(SoundStateManager8986E0) == 0x1c);
static_assert(offsetof(SoundStateManager8986E0, firstState) == 0x10);
static_assert(offsetof(SoundStateManager8986E0, enteredWorld) == 0x18);
static_assert(sizeof(SoundStateManager898700) == 0x1c);
static_assert(offsetof(SoundStateManager898700, firstState) == 0x10);
static_assert(offsetof(SoundStateManager898700, enteredWorld) == 0x18);

void* NFS_THISCALL ConstructStateManager_4d9d10(void*);
void* NFS_THISCALL ConstructStateManager_4d9d40(void*);

}  // namespace nfs::audio
