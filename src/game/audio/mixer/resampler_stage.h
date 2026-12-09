#pragma once
#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#endif

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) ResamplerState {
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
    unsigned char unk_1b;
    unsigned rate;
    unsigned position;
#if defined(__x86_64__)
    void (*resampleEntry)(int, const float*, float*, int*, unsigned*, unsigned, unsigned);
#else
    unsigned resampleEntry;
#endif
    short primed;
    short historyLength;
    unsigned history[4];
};
#if !defined(__x86_64__)
static_assert(sizeof(ResamplerState) == 0x3c);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(ResamplerState, rate) == 0x1c);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(ResamplerState, history) == 0x2c);
#endif

class ResamplerStage {
public:
    static unsigned SetRate(ResamplerState*, unsigned fixedRate);
    static int Initialize(ResamplerState*, unsigned flags, unsigned mode);
    static int Pull(ResamplerState*, int count, const float* first, float* second);
private:
    static unsigned SetRateIncoming(volatile unsigned*);
    static int InitializeIncoming(volatile unsigned*);
    static int PullIncoming(volatile unsigned*);
};
} // namespace nfs::audio
