#pragma once
#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#endif

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) ResonatorState {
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
    int sampleRate;
    float centre;
    float width;
    float pole;
    float tap;
    float level;
    float unk_34;
    unsigned previousWord;
    unsigned olderWord;
};
#if !defined(__x86_64__)
static_assert(sizeof(ResonatorState) == 0x40);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(ResonatorState, sampleRate) == 0x1c);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(ResonatorState, previousWord) == 0x38);
#endif

class ResonatorStage {
public:
    static int Initialize(ResonatorState*);
    static void Configure(ResonatorState*, const int* fixedPoint);
    static int Pull(ResonatorState*, int, const float*, float*);
    static void Process(ResonatorState*, int, const float*, float*);
private:
    static void ConfigureIncoming(volatile unsigned*);
    static int PullIncoming(volatile unsigned*);
    static void ProcessIncoming(volatile unsigned*);
};
} // namespace nfs::audio
