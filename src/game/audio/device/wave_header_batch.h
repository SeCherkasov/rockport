#pragma once

#include <cstddef>

namespace nfs::audio {

// Shared native WAVEHDR and inline sample storage used by voice capture/output.
struct __attribute__((may_alias)) WaveAudioBlock {
    void* data;
    unsigned bytes;
    unsigned unknown08[2];
    unsigned flags;
    unsigned loops;
    unsigned unknown18[2];
    unsigned samples[0x230];
};
static_assert(offsetof(WaveAudioBlock, flags) == 0x10);
static_assert(offsetof(WaveAudioBlock, loops) == 0x14);
static_assert(offsetof(WaveAudioBlock, samples) == 0x20);
static_assert(sizeof(WaveAudioBlock) == 0x8e0);

class WaveHeaderBatch final {
public:
    // Native 8658A0: EAX=blocks, EBX=device, two caller-owned stack words.
    static int PrepareEntry(int count, int playback)
        __attribute__((naked, noipa));
    static int Prepare(WaveAudioBlock* blocks, void* device,
                       const volatile unsigned* incoming)
        __attribute__((noipa, force_align_arg_pointer));
};

} // namespace nfs::audio
