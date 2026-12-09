#pragma once
#include "core/hook.h"
#include "game/containers/linked_list.h"
#include <cstddef>

namespace nfs::audio {
// cSTICH_PlayBack: three embedded rings, allocated as1C by AudioSystemDriver.
struct StitchPlayback {
    volatile unsigned vtable;
    containers::RingLinks stitches[3];

    StitchPlayback* Construct();
    void Destroy();
    StitchPlayback* Delete(const volatile unsigned& flags);
    static StitchPlayback* NFS_THISCALL DeleteEntry(StitchPlayback*, unsigned);
    unsigned Get(unsigned bank, unsigned position);
    void DestroyAll();
    static void Update();
    static int Prune(const volatile unsigned* arguments);
};
static_assert(offsetof(StitchPlayback, stitches) == 4);
static_assert(sizeof(StitchPlayback) == 0x1c);

void* NFS_THISCALL cSTICH_PlayBack_cSTICH_PlayBack(void*);
void NFS_THISCALL DestroyPlayback_4c7900(void*);
void NFS_THISCALL DestroyAllStitches_4c7980(void*);
unsigned NFS_THISCALL GetStitch_4ba760(void*, unsigned, unsigned);
void NFS_THISCALL Update_4cab00(void*, unsigned);
int PrunePlayBack_4ceb80(int, int, int);
}
