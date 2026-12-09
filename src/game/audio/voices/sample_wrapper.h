#pragma once
#include "core/original.h"
#include <cstddef>
#include <cstdint>

namespace nfs::audio {
struct __attribute__((packed)) SampleDescriptor {
    std::uint8_t sample;
    std::int8_t kind;
    std::uint16_t volume;
    std::uint16_t pitch;
    std::uint16_t unk_06;
    std::uint16_t pan;
    std::uint16_t volumeSpread;
    std::int16_t pitchSpread;
    std::uint8_t rank;
};
struct SampleSettings {
    unsigned unk_00;
    int volume;
    int headroom;
    int pan;
    unsigned unk_10;
    int unk_14;
};

// Pool9120C4 supplies 1C-byte records; initialization leaves the rolled words
// untouched until Play. There is no evidence of a wrapper vtable or factory.
class SampleWrapper final {
public:
    volatile int state;
    SampleDescriptor* volatile descriptor;
    void* volatile voice0;
    void* volatile voice1;
    void* volatile voice2;
    volatile int rolledVolume;
    volatile int rolledPitch;

    void Initialize(SampleDescriptor* source);
    void Destroy();
    void Destruct();
    SampleWrapper* Delete(const volatile unsigned& flags);
    void Play(volatile unsigned& settingsWord);
    void Update(volatile unsigned& settingsWord);
    static int Prune(volatile unsigned* arguments);
private:
    void RollVolume();
    void RollPitch(SampleDescriptor* held, int testedSpread);
    void StartVoice(unsigned kind, SampleSettings* settings,
                    const volatile unsigned& scaledWord, int pitch, int pan);
    void PublishVoice(unsigned slot, void* initialVoice, volatile unsigned& settingsWord,
                      int scaled, int pitch, volatile unsigned& count, const void* initialSettings);
};
static_assert(offsetof(SampleWrapper, descriptor) == 4);
static_assert(offsetof(SampleWrapper, voice1) == 0xc);
static_assert(offsetof(SampleWrapper, rolledVolume) == 0x14);
static_assert(sizeof(SampleWrapper) == 0x1c);
static_assert(offsetof(SampleDescriptor, rank) == 0xe);
static_assert(sizeof(SampleSettings) == 0x18);

void NFS_THISCALL PlaySample_4c7a00(SampleWrapper*, SampleSettings*);
void NFS_THISCALL UpdateSample_4cac10(SampleWrapper*, const void*);
void NFS_THISCALL DestroySample_4cab80(SampleWrapper*);
void NFS_THISCALL DestructSample_4cc6b0(SampleWrapper*);
SampleWrapper* NFS_THISCALL DeleteSample_4cce20(SampleWrapper*, unsigned);
int PruneSamples_4cece0(int, int, int);
}
