#pragma once

#include <cstddef>
#include "core/original.h"
#include "game/sim/connection.h"

namespace nfs::audio {
// The reference caches its scene and position views at +4/+8.
struct HeliWorldReference {
    unsigned unk_00;
    void* volatile scene;
    const float* volatile position;
    unsigned unk_0c;
};

// HeliSoundConn: factory4CC8B0 allocates exactly 0x28 bytes.
struct HeliSoundConn {
    sim::SimConnection base;
    unsigned char unk_10;
    unsigned char volatile registered;
    unsigned char unk_12[2];
    void* volatile state;
    HeliWorldReference reference;

    HeliSoundConn* Construct(volatile unsigned& parameterWord);
    void Destroy();
    HeliSoundConn* Delete(const volatile unsigned& flags);
    static HeliSoundConn* Create(const volatile unsigned& parameterWord);
    unsigned Release();
    unsigned IsReady() const;
    void UpdateState(volatile unsigned& deltaWord);

private:
    void CopySceneAndPreviousPosition();
    void PublishPosition();
    void DeriveVelocity(volatile unsigned& deltaWord);
    void PublishSpeed();
    friend struct HeliConnectionUpdate;
};
static_assert(offsetof(HeliSoundConn, registered) == 0x11);
static_assert(offsetof(HeliSoundConn, state) == 0x14);
static_assert(offsetof(HeliSoundConn, reference) == 0x18);
static_assert(offsetof(HeliWorldReference, scene) == 4);
static_assert(offsetof(HeliWorldReference, position) == 8);
static_assert(sizeof(HeliSoundConn) == 0x28);

void* NFS_THISCALL ConstructHeliSoundConn_4cb090(void*, void*);
void* CreateHeliSoundConn_4cc8b0(void*);
void NFS_THISCALL DestroyHeliSoundConn_4cc910(void*);
void NFS_THISCALL UnregisterHeliSoundState(void* state);
void* NFS_THISCALL DeleteHeliSoundConn_4ccef0(void*, unsigned);
void NFS_THISCALL UpdateHeliSoundConn_4b1a10(void*, float);
unsigned NFS_THISCALL ReleaseHeliSoundConn_4cb1e0(void*);
unsigned NFS_THISCALL HeliSoundConnReady_4cb1f0(void*);
void NFS_STDCALL HeliSoundConnReceive_4cb1d0(unsigned);
}
