#pragma once
#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#endif

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) GainSignalState {
#if defined(__x86_64__)
    NativeSignalPull pullEntry;
    NativeSignalRelease releaseEntry;
#else
    unsigned pullEntry;
    unsigned releaseEntry;
#endif
    void* source;
    unsigned unk_0c;
    unsigned unk_10;
    unsigned unk_14;
    unsigned short unk_18;
    unsigned char sourceFlag;
    unsigned char active;
    float gain;
};
#if !defined(__x86_64__)
static_assert(sizeof(GainSignalState) == 0x20);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(GainSignalState, sourceFlag) == 0x1a);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(GainSignalState, gain) == 0x1c);
#endif

class GainSignalStage {
public:
    static int Initialize(GainSignalState*);
    static void Configure(GainSignalState*, const int* gain);
    static int Pull(GainSignalState*, int count, const float* input, float* output);
private:
    static void ConfigureIncoming(volatile unsigned*);
    static int PullIncoming(volatile unsigned*);
};
} // namespace nfs::audio
