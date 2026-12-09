#pragma once

#include <cstddef>
#include "core/original.h"

namespace nfs::audio {

struct StitchDescriptor {
    unsigned unk_00;
    unsigned unk_04;
    volatile signed char category;
    volatile unsigned char sampleCount;
    unsigned char unk_0a[6];
    unsigned char* volatile samples;
};
static_assert(offsetof(StitchDescriptor, samples) == 0x10);

struct StitchSettings {
    volatile unsigned unk_00;
    volatile unsigned level;
    volatile unsigned unk_08;
    volatile unsigned unk_0c;
    volatile unsigned unk_10;
    volatile unsigned unk_14;
};
static_assert(sizeof(StitchSettings) == 0x18);

// 4B0C50 writes through +68; the owning pool allocates 6C-byte records.
struct StitchWrapper {
    volatile unsigned vtable;
    StitchSettings settings;
    StitchDescriptor* volatile descriptor;
    volatile unsigned char pending;
    unsigned char unk_21[3];
    void* volatile samples[18];

    StitchWrapper* Construct(const volatile unsigned& descriptorWord);
    void Destroy();
    StitchWrapper* Delete(const volatile unsigned& flags);
    void ReleaseAll();
    void Play(const volatile unsigned& settingsWord);
    void Update(const volatile unsigned& settingsWord);
    void PlaySettings(const volatile unsigned* arguments);

private:
    void TakeSamples(StitchDescriptor* initialDescriptor);
    void TrimCategory(const volatile int& category);
};
static_assert(offsetof(StitchWrapper, settings) == 4);
static_assert(offsetof(StitchWrapper, descriptor) == 0x1c);
static_assert(offsetof(StitchWrapper, pending) == 0x20);
static_assert(offsetof(StitchWrapper, samples) == 0x24);
static_assert(sizeof(StitchWrapper) == 0x6c);

// Existing native interfaces stay available to the other accepted owners.
void* NFS_THISCALL cStichWrapper_cStichWrapper(void*, void*);
void NFS_THISCALL cStichWrapper_Play(void*, const unsigned*);
void NFS_THISCALL cStichWrapper_Update(void*, const void*);
void NFS_THISCALL ReleaseAll_4cce50(void*);
void NFS_THISCALL Play_4cfce0(void*, unsigned, unsigned, unsigned);
void* NFS_THISCALL DeleteStitchWrapper_4ce3a0(void*, unsigned);

}  // namespace nfs::audio
