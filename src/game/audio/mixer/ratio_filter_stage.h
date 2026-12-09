#pragma once
#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#endif

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) RatioFilterMemory {
    float history[8];
    float taps[5];
    float ratio;
};
struct __attribute__((may_alias)) RatioFilterState {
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
    RatioFilterMemory filter;
};
#if !defined(__x86_64__)
static_assert(offsetof(RatioFilterState, filter) == 0x1c);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(RatioFilterMemory, ratio) == 0x34);
#endif

class RatioFilterStage {
public:
    static int Initialize(RatioFilterState*);
    static void Configure(RatioFilterState*, const int* fixedPoint);
    static int Pull(RatioFilterState*, int, const float*, float*);
private:
    static void ConfigureIncoming(volatile unsigned*);
    static int PullIncoming(volatile unsigned*);
};
} // namespace nfs::audio
