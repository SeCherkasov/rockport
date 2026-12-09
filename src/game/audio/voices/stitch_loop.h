#pragma once
#include <cstddef>
#include "core/original.h"
#include "game/audio/voices/stitch_wrapper.h"

namespace nfs::audio {
// The native constructor writes through +0x12; the road-noise owner allocates 0x14.
// This record has no native vptr: word0 is the collection key.
struct StitchLoop {
    volatile unsigned collectionKey;
    StitchDescriptor* volatile descriptor;
    StitchWrapper* volatile voices[2];
    volatile unsigned short reload;
    volatile unsigned short remaining;

    StitchLoop* Construct(const volatile unsigned& keyWord);
    void Destroy();
    StitchLoop* Delete(const volatile unsigned& flagsWord);
    void Update(const volatile unsigned* arguments);
private:
    void RetireVoices(const void* settings);
    void StartVoice(unsigned slot, StitchWrapper* voice);
    void RefillVoice(unsigned slot);
};
static_assert(offsetof(StitchLoop, descriptor) == 4);
static_assert(offsetof(StitchLoop, voices) == 8);
static_assert(offsetof(StitchLoop, remaining) == 0x12);
static_assert(sizeof(StitchLoop) == 0x14);

void* NFS_THISCALL ConstructStitchLoop_4cfd10(void*, unsigned);
void NFS_THISCALL Destroy_4b0e30(void*);
void NFS_THISCALL cStitchLoop_Update(void*, const void*, float);
void* NFS_THISCALL DeleteStitchLoop_4daca0(void*, unsigned);
}
