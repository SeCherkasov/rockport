#pragma once
#if defined(__x86_64__)
#include "game/audio/mixer/native_signal_stage.h"
#endif

#include "core/original.h"
#include <cstddef>

namespace nfs::audio {
struct __attribute__((may_alias)) SingleCutoffFilterMemory {
    float history[8];
    float taps[5];
    float unk_34;
    float cutoff;
};
struct __attribute__((may_alias)) SingleCutoffFilterState {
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
    SingleCutoffFilterMemory filter;
};
#if !defined(__x86_64__)
static_assert(sizeof(SingleCutoffFilterState) == 0x58);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(SingleCutoffFilterState, filter) == 0x1c);
#endif
#if !defined(__x86_64__)
static_assert(offsetof(SingleCutoffFilterMemory, cutoff) == 0x38);
#endif

class SingleCutoffFilterStage {
public:
    static int Initialize(SingleCutoffFilterState*);
    static void Configure(SingleCutoffFilterState*, const int* fixedPoint);
    static int Pull(SingleCutoffFilterState*, int, const float*, float*);
private:
    static void ConfigureIncoming(volatile unsigned*);
    static int PullIncoming(volatile unsigned*);
};
} // namespace nfs::audio
